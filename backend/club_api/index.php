<?php
declare(strict_types=1);

require_once __DIR__ . '/config.php';

sendHeaders();

$method = strtoupper($_SERVER['REQUEST_METHOD'] ?? 'GET');
$route  = trim((string)($_GET['route'] ?? ''), '/');

// ------------------------------------------------------------
// Public Routes
// ------------------------------------------------------------
if ($route === 'health' && $method === 'GET') {
    getDb();
    ok(['status' => 'online']);
}

if ($route === 'auth/login' && $method === 'POST') {
    $body = getJsonBody();
    $login = trim((string)($body['username'] ?? ''));
    $password = (string)($body['password'] ?? '');
    if ($login === '' || $password === '') {
        fail(400, 'Veuillez saisir votre identifiant et votre mot de passe.');
    }

    $db = getDb();
    $stmt = $db->prepare('SELECT * FROM users WHERE username = ? OR email = ? LIMIT 1');
    $stmt->execute([$login, $login]);
    $user = $stmt->fetch();

    if (!$user || !password_verify($password, $user['password_hash'])) {
        fail(401, 'Identifiant ou mot de passe incorrect.');
    }
    if ((int)$user['is_active'] !== 1) {
        fail(403, 'Ce compte est désactivé. Contactez un administrateur.');
    }

    // Opportunistically clean expired tokens
    $db->exec('DELETE FROM auth_tokens WHERE expires_at <= NOW()');

    $token = bin2hex(random_bytes(32));
    $ins = $db->prepare('INSERT INTO auth_tokens (token, user_id, expires_at) VALUES (?, ?, DATE_ADD(NOW(), INTERVAL ? HOUR))');
    $ins->execute([$token, (int)$user['id'], TOKEN_TTL_HOURS]);

    ok([
        'token' => $token,
        'user'  => buildUserPayload($db, $user),
    ], 'Connexion réussie.');
}

// ------------------------------------------------------------
// Authenticated Routes
// ------------------------------------------------------------
$authUser = requireAuth();
$db = getDb();
refreshExpiredMemberships($db);

switch ($route) {
    case 'auth/logout':
        if ($method !== 'POST') fail(405, 'Méthode non autorisée.');
        $del = $db->prepare('DELETE FROM auth_tokens WHERE token = ?');
        $del->execute([$authUser['token']]);
        ok(null, 'Déconnecté.');

    case 'auth/me':
        if ($method !== 'GET') fail(405, 'Méthode non autorisée.');
        $stmt = $db->prepare('SELECT * FROM users WHERE id = ?');
        $stmt->execute([$authUser['id']]);
        $row = $stmt->fetch();
        ok(buildUserPayload($db, $row));

    case 'auth/change-password':
        if ($method !== 'POST') fail(405, 'Méthode non autorisée.');
        $body = getJsonBody();
        $oldPass = (string)($body['old_password'] ?? '');
        $newPass = (string)($body['new_password'] ?? '');
        if (strlen($newPass) < 4) {
            fail(400, 'Le nouveau mot de passe doit contenir au moins 4 caractères.');
        }
        $stmt = $db->prepare('SELECT password_hash FROM users WHERE id = ?');
        $stmt->execute([$authUser['id']]);
        $hash = $stmt->fetchColumn();
        if (!$hash || !password_verify($oldPass, (string)$hash)) {
            fail(400, 'Mot de passe actuel incorrect.');
        }
        $upd = $db->prepare('UPDATE users SET password_hash = ? WHERE id = ?');
        $upd->execute([password_hash($newPass, PASSWORD_BCRYPT), $authUser['id']]);
        ok(null, 'Mot de passe mis à jour.');

    case 'profile':
        if ($method !== 'PUT') fail(405, 'Méthode non autorisée.');
        $body = getJsonBody();
        $email = nullableStr($body['email'] ?? null);
        $phone = nullableStr($body['phone'] ?? null);
        try {
            $stmt = $db->prepare('UPDATE users SET email = ?, phone = ? WHERE id = ?');
            $stmt->execute([$email, $phone, $authUser['id']]);
            if ($authUser['role'] === 'member' && array_key_exists('emergency_contact', $body)) {
                $mStmt = $db->prepare('UPDATE members SET emergency_contact = ? WHERE user_id = ?');
                $mStmt->execute([nullableStr($body['emergency_contact']), $authUser['id']]);
            }
        } catch (PDOException $e) {
            if ($e->getCode() === '23000') fail(409, 'Cet email est déjà utilisé par un autre compte.');
            throw $e;
        }
        $stmt = $db->prepare('SELECT * FROM users WHERE id = ?');
        $stmt->execute([$authUser['id']]);
        ok(buildUserPayload($db, $stmt->fetch()), 'Profil mis à jour.');

    case 'dashboard':
        if ($method !== 'GET') fail(405, 'Méthode non autorisée.');
        handleDashboard($db, $authUser);

    case 'employees':
        requireRole($authUser, ['admin']);
        handleEmployees($db, $method);

    case 'employees/reset-password':
        requireRole($authUser, ['admin']);
        if ($method !== 'POST') fail(405, 'Méthode non autorisée.');
        handleResetPassword($db, 'employee');

    case 'members':
        requireRole($authUser, ['admin', 'employee']);
        handleMembers($db, $method);

    case 'members/reset-password':
        requireRole($authUser, ['admin', 'employee']);
        if ($method !== 'POST') fail(405, 'Méthode non autorisée.');
        handleResetPassword($db, 'member');

    case 'plans':
        handlePlans($db, $method, $authUser);

    case 'memberships':
        handleMemberships($db, $method, $authUser);

    case 'payments':
        if ($method !== 'GET') fail(405, 'Méthode non autorisée.');
        handlePayments($db, $authUser);

    case 'sessions':
        handleSessions($db, $method, $authUser);

    case 'reservations':
        handleReservations($db, $method, $authUser);

    default:
        fail(404, 'Route API introuvable : ' . $route);
}

// ============================================================
// Helper Functions
// ============================================================

function nullableStr(mixed $v): ?string {
    if ($v === null) return null;
    $s = trim((string)$v);
    return $s === '' ? null : $s;
}

function buildUserPayload(PDO $db, array $user): array {
    $payload = [
        'id'         => (int)$user['id'],
        'username'   => $user['username'],
        'email'      => $user['email'],
        'role'       => $user['role'],
        'first_name' => $user['first_name'],
        'last_name'  => $user['last_name'],
        'phone'      => $user['phone'],
        'is_active'  => (int)$user['is_active'],
        'created_at' => $user['created_at'],
    ];
    if ($user['role'] === 'employee') {
        $stmt = $db->prepare('SELECT position, hire_date, salary, status FROM employees WHERE user_id = ?');
        $stmt->execute([(int)$user['id']]);
        if ($emp = $stmt->fetch()) {
            $payload['employee'] = $emp;
        }
    } elseif ($user['role'] === 'member') {
        $stmt = $db->prepare('SELECT age, date_of_birth, registration_date, emergency_contact FROM members WHERE user_id = ?');
        $stmt->execute([(int)$user['id']]);
        if ($mem = $stmt->fetch()) {
            $payload['member'] = $mem;
        }
    }
    return $payload;
}

function handleDashboard(PDO $db, array $authUser): void {
    $role = $authUser['role'];
    if ($role === 'member') {
        $uid = $authUser['id'];
        $curStmt = $db->prepare(
            "SELECT m.*, p.name AS plan_name, p.duration_days,
                    DATEDIFF(m.end_date, CURDATE()) AS days_remaining
             FROM memberships m
             JOIN membership_plans p ON p.id = m.plan_id
             WHERE m.member_id = ?
             ORDER BY FIELD(m.status, 'active', 'frozen', 'expired', 'cancelled'), m.end_date DESC
             LIMIT 1"
        );
        $curStmt->execute([$uid]);
        $currentMembership = $curStmt->fetch() ?: null;

        $upCnt = $db->prepare(
            "SELECT COUNT(*) FROM reservations r
             JOIN sessions s ON s.id = r.session_id
             WHERE r.member_id = ? AND r.status = 'confirmed' AND s.session_date >= CURDATE() AND s.status = 'scheduled'"
        );
        $upCnt->execute([$uid]);

        $attCnt = $db->prepare("SELECT COUNT(*) FROM reservations WHERE member_id = ? AND status = 'attended'");
        $attCnt->execute([$uid]);

        $upList = $db->prepare(
            "SELECT r.id AS reservation_id, s.id AS session_id, s.sport, s.session_date, s.session_time,
                    s.room, s.type, r.status,
                    CONCAT(u.first_name, ' ', u.last_name) AS coach_name
             FROM reservations r
             JOIN sessions s ON s.id = r.session_id
             LEFT JOIN users u ON u.id = s.coach_id
             WHERE r.member_id = ? AND r.status = 'confirmed' AND s.session_date >= CURDATE()
             ORDER BY s.session_date ASC, s.session_time ASC
             LIMIT 8"
        );
        $upList->execute([$uid]);

        ok([
            'current_membership' => $currentMembership,
            'upcoming_count'     => (int)$upCnt->fetchColumn(),
            'attended_count'     => (int)$attCnt->fetchColumn(),
            'upcoming_sessions'  => $upList->fetchAll(),
        ]);
    }

    $totalMembers = (int)$db->query('SELECT COUNT(*) FROM members')->fetchColumn();
    $activeMemberships = (int)$db->query("SELECT COUNT(DISTINCT member_id) FROM memberships WHERE status = 'active' AND end_date >= CURDATE()")->fetchColumn();
    $expiringSoon = (int)$db->query("SELECT COUNT(*) FROM memberships WHERE status = 'active' AND end_date BETWEEN CURDATE() AND DATE_ADD(CURDATE(), INTERVAL 7 DAY)")->fetchColumn();
    $activeEmployees = (int)$db->query("SELECT COUNT(*) FROM employees WHERE status = 'active'")->fetchColumn();
    $upcomingSessions = (int)$db->query("SELECT COUNT(*) FROM sessions WHERE status = 'scheduled' AND session_date >= CURDATE()")->fetchColumn();
    $todaySessions = (int)$db->query("SELECT COUNT(*) FROM sessions WHERE status = 'scheduled' AND session_date = CURDATE()")->fetchColumn();
    $totalRevenue = (float)$db->query('SELECT COALESCE(SUM(amount), 0) FROM payments')->fetchColumn();
    $confirmedRes = (int)$db->query("SELECT COUNT(*) FROM reservations WHERE status = 'confirmed'")->fetchColumn();

    $expList = $db->query(
        "SELECT m.id, u.id AS member_id, CONCAT(u.first_name, ' ', u.last_name) AS member_name,
                p.name AS plan_name, m.end_date, DATEDIFF(m.end_date, CURDATE()) AS days_remaining
         FROM memberships m
         JOIN users u ON u.id = m.member_id
         JOIN membership_plans p ON p.id = m.plan_id
         WHERE m.status = 'active' AND m.end_date BETWEEN CURDATE() AND DATE_ADD(CURDATE(), INTERVAL 14 DAY)
         ORDER BY m.end_date ASC
         LIMIT 8"
    )->fetchAll();

    $nextSessions = $db->query(
        "SELECT s.id, s.sport, s.session_date, s.session_time, s.room, s.type, s.capacity,
                CONCAT(COALESCE(u.first_name, ''), ' ', COALESCE(u.last_name, '')) AS coach_name,
                (SELECT COUNT(*) FROM reservations r WHERE r.session_id = s.id AND r.status IN ('confirmed', 'attended')) AS booked_count
         FROM sessions s
         LEFT JOIN users u ON u.id = s.coach_id
         WHERE s.status = 'scheduled' AND s.session_date >= CURDATE()
         ORDER BY s.session_date ASC, s.session_time ASC
         LIMIT 8"
    )->fetchAll();

    $recentPayments = $db->query(
        "SELECT py.id, CONCAT(u.first_name, ' ', u.last_name) AS member_name,
                py.amount, py.method, py.paid_at
         FROM payments py
         JOIN users u ON u.id = py.member_id
         ORDER BY py.paid_at DESC
         LIMIT 8"
    )->fetchAll();

    ok([
        'total_members'          => $totalMembers,
        'active_memberships'     => $activeMemberships,
        'expiring_soon'          => $expiringSoon,
        'active_employees'       => $activeEmployees,
        'upcoming_sessions'      => $upcomingSessions,
        'today_sessions'         => $todaySessions,
        'total_revenue'          => $totalRevenue,
        'confirmed_reservations' => $confirmedRes,
        'expiring_list'          => $expList,
        'next_sessions'          => $nextSessions,
        'recent_payments'        => $recentPayments,
    ]);
}

function handleResetPassword(PDO $db, string $expectedRole): void {
    $body = getJsonBody();
    $userId = (int)($body['user_id'] ?? 0);
    $newPass = (string)($body['new_password'] ?? '');
    if ($userId <= 0 || strlen($newPass) < 4) {
        fail(400, 'ID invalide ou mot de passe trop court (min 4 caractères).');
    }
    $stmt = $db->prepare('UPDATE users SET password_hash = ? WHERE id = ? AND role = ?');
    $stmt->execute([password_hash($newPass, PASSWORD_BCRYPT), $userId, $expectedRole]);
    if ($stmt->rowCount() === 0) {
        fail(404, 'Utilisateur introuvable.');
    }
    $db->prepare('DELETE FROM auth_tokens WHERE user_id = ?')->execute([$userId]);
    ok(null, 'Mot de passe réinitialisé.');
}

function handleEmployees(PDO $db, string $method): void {
    if ($method === 'GET') {
        $q = trim((string)($_GET['q'] ?? ''));
        $sql = 'SELECT u.id, u.username, u.email, u.first_name, u.last_name, u.phone, u.is_active,
                       e.position, e.hire_date, e.salary, e.status
                FROM employees e
                JOIN users u ON u.id = e.user_id';
        $params = [];
        if ($q !== '') {
            $sql .= ' WHERE u.first_name LIKE ? OR u.last_name LIKE ? OR u.username LIKE ? OR e.position LIKE ?';
            $like = "%{$q}%";
            $params = [$like, $like, $like, $like];
        }
        $sql .= ' ORDER BY u.id DESC';
        $stmt = $db->prepare($sql);
        $stmt->execute($params);
        ok($stmt->fetchAll());
    }

    if ($method === 'POST') {
        $b = getJsonBody();
        $username = trim((string)($b['username'] ?? ''));
        $password = (string)($b['password'] ?? 'emp123');
        $first = trim((string)($b['first_name'] ?? ''));
        $last = trim((string)($b['last_name'] ?? ''));
        $position = trim((string)($b['position'] ?? 'Agent d\'accueil'));
        $hireDate = trim((string)($b['hire_date'] ?? date('Y-m-d')));
        $salary = (float)($b['salary'] ?? 0);
        if ($username === '' || $first === '' || $last === '' || strlen($password) < 4) {
            fail(400, 'Identifiant, prénom, nom et mot de passe (min 4 car.) sont requis.');
        }
        try {
            $db->beginTransaction();
            $u = $db->prepare('INSERT INTO users (username, email, password_hash, role, first_name, last_name, phone, is_active) VALUES (?, ?, ?, ?, ?, ?, ?, 1)');
            $u->execute([$username, nullableStr($b['email'] ?? null), password_hash($password, PASSWORD_BCRYPT), 'employee', $first, $last, nullableStr($b['phone'] ?? null)]);
            $uid = (int)$db->lastInsertId();
            $e = $db->prepare('INSERT INTO employees (user_id, position, hire_date, salary, status) VALUES (?, ?, ?, ?, ?)');
            $e->execute([$uid, $position, $hireDate, $salary, $b['status'] ?? 'active']);
            $db->commit();
            ok(['id' => $uid], 'Employé ajouté.');
        } catch (PDOException $ex) {
            if ($db->inTransaction()) $db->rollBack();
            if ($ex->getCode() === '23000') fail(409, 'Identifiant ou email déjà utilisé.');
            throw $ex;
        }
    }

    if ($method === 'PUT') {
        $b = getJsonBody();
        $uid = (int)($b['id'] ?? 0);
        if ($uid <= 0) fail(400, 'ID employé invalide.');
        $status = (string)($b['status'] ?? 'active');
        $isActive = ($status === 'terminated') ? 0 : (int)($b['is_active'] ?? 1);
        try {
            $db->beginTransaction();
            $u = $db->prepare('UPDATE users SET email = ?, first_name = ?, last_name = ?, phone = ?, is_active = ? WHERE id = ? AND role = ?');
            $u->execute([
                nullableStr($b['email'] ?? null),
                trim((string)($b['first_name'] ?? '')),
                trim((string)($b['last_name'] ?? '')),
                nullableStr($b['phone'] ?? null),
                $isActive,
                $uid,
                'employee',
            ]);
            $e = $db->prepare('UPDATE employees SET position = ?, hire_date = ?, salary = ?, status = ? WHERE user_id = ?');
            $e->execute([
                trim((string)($b['position'] ?? '')),
                trim((string)($b['hire_date'] ?? date('Y-m-d'))),
                (float)($b['salary'] ?? 0),
                $status,
                $uid,
            ]);
            $db->commit();
            if ($isActive === 0) {
                $db->prepare('DELETE FROM auth_tokens WHERE user_id = ?')->execute([$uid]);
            }
            ok(['id' => $uid], 'Employé mis à jour.');
        } catch (PDOException $ex) {
            if ($db->inTransaction()) $db->rollBack();
            if ($ex->getCode() === '23000') fail(409, 'Email déjà utilisé.');
            throw $ex;
        }
    }

    if ($method === 'DELETE') {
        $uid = (int)($_GET['id'] ?? 0);
        if ($uid <= 0) fail(400, 'ID employé invalide.');
        $stmt = $db->prepare('DELETE FROM users WHERE id = ? AND role = ?');
        $stmt->execute([$uid, 'employee']);
        if ($stmt->rowCount() === 0) fail(404, 'Employé introuvable.');
        ok(null, 'Employé supprimé.');
    }

    fail(405, 'Méthode non autorisée.');
}

function handleMembers(PDO $db, string $method): void {
    if ($method === 'GET') {
        $q = trim((string)($_GET['q'] ?? ''));
        $sql = "SELECT u.id, u.username, u.email, u.first_name, u.last_name, u.phone, u.is_active,
                       m.age, m.date_of_birth, m.registration_date, m.emergency_contact,
                       (SELECT ms.status FROM memberships ms WHERE ms.member_id = u.id
                        ORDER BY FIELD(ms.status, 'active', 'frozen', 'expired', 'cancelled'), ms.end_date DESC LIMIT 1) AS membership_status,
                       (SELECT ms.end_date FROM memberships ms WHERE ms.member_id = u.id
                        ORDER BY FIELD(ms.status, 'active', 'frozen', 'expired', 'cancelled'), ms.end_date DESC LIMIT 1) AS membership_end,
                       (SELECT p.name FROM memberships ms JOIN membership_plans p ON p.id = ms.plan_id WHERE ms.member_id = u.id
                        ORDER BY FIELD(ms.status, 'active', 'frozen', 'expired', 'cancelled'), ms.end_date DESC LIMIT 1) AS plan_name
                FROM members m
                JOIN users u ON u.id = m.user_id";
        $params = [];
        if ($q !== '') {
            $sql .= ' WHERE u.first_name LIKE ? OR u.last_name LIKE ? OR u.username LIKE ? OR u.phone LIKE ?';
            $like = "%{$q}%";
            $params = [$like, $like, $like, $like];
        }
        $sql .= ' ORDER BY u.id DESC';
        $stmt = $db->prepare($sql);
        $stmt->execute($params);
        ok($stmt->fetchAll());
    }

    if ($method === 'POST') {
        $b = getJsonBody();
        $username = trim((string)($b['username'] ?? ''));
        $password = (string)($b['password'] ?? 'member123');
        $first = trim((string)($b['first_name'] ?? ''));
        $last = trim((string)($b['last_name'] ?? ''));
        $age = isset($b['age']) && $b['age'] !== '' ? (int)$b['age'] : null;
        $regDate = trim((string)($b['registration_date'] ?? date('Y-m-d')));
        if ($username === '' || $first === '' || $last === '' || strlen($password) < 4) {
            fail(400, 'Identifiant, prénom, nom et mot de passe (min 4 car.) sont requis.');
        }
        try {
            $db->beginTransaction();
            $u = $db->prepare('INSERT INTO users (username, email, password_hash, role, first_name, last_name, phone, is_active) VALUES (?, ?, ?, ?, ?, ?, ?, 1)');
            $u->execute([$username, nullableStr($b['email'] ?? null), password_hash($password, PASSWORD_BCRYPT), 'member', $first, $last, nullableStr($b['phone'] ?? null)]);
            $uid = (int)$db->lastInsertId();
            $m = $db->prepare('INSERT INTO members (user_id, age, registration_date, emergency_contact) VALUES (?, ?, ?, ?)');
            $m->execute([$uid, $age, $regDate, nullableStr($b['emergency_contact'] ?? null)]);
            $db->commit();
            ok(['id' => $uid], 'Adhérent ajouté.');
        } catch (PDOException $ex) {
            if ($db->inTransaction()) $db->rollBack();
            if ($ex->getCode() === '23000') fail(409, 'Identifiant ou email déjà utilisé.');
            throw $ex;
        }
    }

    if ($method === 'PUT') {
        $b = getJsonBody();
        $uid = (int)($b['id'] ?? 0);
        if ($uid <= 0) fail(400, 'ID adhérent invalide.');
        $isActive = array_key_exists('is_active', $b) ? (int)$b['is_active'] : 1;
        try {
            $db->beginTransaction();
            $u = $db->prepare('UPDATE users SET email = ?, first_name = ?, last_name = ?, phone = ?, is_active = ? WHERE id = ? AND role = ?');
            $u->execute([
                nullableStr($b['email'] ?? null),
                trim((string)($b['first_name'] ?? '')),
                trim((string)($b['last_name'] ?? '')),
                nullableStr($b['phone'] ?? null),
                $isActive,
                $uid,
                'member',
            ]);
            $m = $db->prepare('UPDATE members SET age = ?, registration_date = ?, emergency_contact = ? WHERE user_id = ?');
            $m->execute([
                isset($b['age']) && $b['age'] !== '' ? (int)$b['age'] : null,
                trim((string)($b['registration_date'] ?? date('Y-m-d'))),
                nullableStr($b['emergency_contact'] ?? null),
                $uid,
            ]);
            $db->commit();
            if ($isActive === 0) {
                $db->prepare('DELETE FROM auth_tokens WHERE user_id = ?')->execute([$uid]);
            }
            ok(['id' => $uid], 'Adhérent mis à jour.');
        } catch (PDOException $ex) {
            if ($db->inTransaction()) $db->rollBack();
            if ($ex->getCode() === '23000') fail(409, 'Email déjà utilisé.');
            throw $ex;
        }
    }

    if ($method === 'DELETE') {
        $uid = (int)($_GET['id'] ?? 0);
        if ($uid <= 0) fail(400, 'ID adhérent invalide.');
        $stmt = $db->prepare('DELETE FROM users WHERE id = ? AND role = ?');
        $stmt->execute([$uid, 'member']);
        if ($stmt->rowCount() === 0) fail(404, 'Adhérent introuvable.');
        ok(null, 'Adhérent supprimé.');
    }

    fail(405, 'Méthode non autorisée.');
}

function handlePlans(PDO $db, string $method, array $authUser): void {
    if ($method === 'GET') {
        $onlyActive = isset($_GET['active']) && $_GET['active'] === '1';
        $sql = 'SELECT * FROM membership_plans' . ($onlyActive ? ' WHERE is_active = 1' : '') . ' ORDER BY price ASC';
        ok($db->query($sql)->fetchAll());
    }

    requireRole($authUser, ['admin']);

    if ($method === 'POST') {
        $b = getJsonBody();
        $name = trim((string)($b['name'] ?? ''));
        $days = (int)($b['duration_days'] ?? 30);
        $price = (float)($b['price'] ?? 0);
        if ($name === '' || $days <= 0) fail(400, 'Nom et durée (> 0 jours) requis.');
        $stmt = $db->prepare('INSERT INTO membership_plans (name, duration_days, price, description, is_active) VALUES (?, ?, ?, ?, ?)');
        $stmt->execute([$name, $days, $price, nullableStr($b['description'] ?? null), (int)($b['is_active'] ?? 1)]);
        ok(['id' => (int)$db->lastInsertId()], 'Formule ajoutée.');
    }

    if ($method === 'PUT') {
        $b = getJsonBody();
        $id = (int)($b['id'] ?? 0);
        if ($id <= 0) fail(400, 'ID formule invalide.');
        $stmt = $db->prepare('UPDATE membership_plans SET name = ?, duration_days = ?, price = ?, description = ?, is_active = ? WHERE id = ?');
        $stmt->execute([
            trim((string)($b['name'] ?? '')),
            (int)($b['duration_days'] ?? 30),
            (float)($b['price'] ?? 0),
            nullableStr($b['description'] ?? null),
            (int)($b['is_active'] ?? 1),
            $id,
        ]);
        ok(['id' => $id], 'Formule mise à jour.');
    }

    if ($method === 'DELETE') {
        $id = (int)($_GET['id'] ?? 0);
        if ($id <= 0) fail(400, 'ID formule invalide.');
        try {
            $stmt = $db->prepare('DELETE FROM membership_plans WHERE id = ?');
            $stmt->execute([$id]);
            ok(null, 'Formule supprimée.');
        } catch (PDOException $e) {
            if ($e->getCode() === '23000') {
                fail(409, 'Impossible de supprimer une formule déjà utilisée par des abonnements. Désactivez-la à la place.');
            }
            throw $e;
        }
    }

    fail(405, 'Méthode non autorisée.');
}

function handleMemberships(PDO $db, string $method, array $authUser): void {
    if ($method === 'GET') {
        $params = [];
        $where = [];
        if ($authUser['role'] === 'member') {
            $where[] = 'ms.member_id = ?';
            $params[] = $authUser['id'];
        } elseif (!empty($_GET['member_id'])) {
            $where[] = 'ms.member_id = ?';
            $params[] = (int)$_GET['member_id'];
        }
        $status = trim((string)($_GET['status'] ?? ''));
        if ($status !== '' && $status !== 'all') {
            if ($status === 'expiring') {
                $where[] = "ms.status = 'active' AND ms.end_date BETWEEN CURDATE() AND DATE_ADD(CURDATE(), INTERVAL 7 DAY)";
            } else {
                $where[] = 'ms.status = ?';
                $params[] = $status;
            }
        }
        $sql = "SELECT ms.id, ms.member_id, CONCAT(u.first_name, ' ', u.last_name) AS member_name,
                       ms.plan_id, p.name AS plan_name, p.duration_days,
                       ms.start_date, ms.end_date, ms.price_paid, ms.status,
                       DATEDIFF(ms.end_date, CURDATE()) AS days_remaining,
                       ms.created_at
                FROM memberships ms
                JOIN users u ON u.id = ms.member_id
                JOIN membership_plans p ON p.id = ms.plan_id";
        if ($where) {
            $sql .= ' WHERE ' . implode(' AND ', $where);
        }
        $sql .= ' ORDER BY ms.start_date DESC, ms.id DESC';
        $stmt = $db->prepare($sql);
        $stmt->execute($params);
        ok($stmt->fetchAll());
    }

    requireRole($authUser, ['admin', 'employee']);

    if ($method === 'POST') {
        $b = getJsonBody();
        $memberId = (int)($b['member_id'] ?? 0);
        $planId = (int)($b['plan_id'] ?? 0);
        $startDate = trim((string)($b['start_date'] ?? date('Y-m-d')));
        $methodPay = (string)($b['payment_method'] ?? 'cash');
        $recordPayment = !array_key_exists('record_payment', $b) || (bool)$b['record_payment'];

        if ($memberId <= 0 || $planId <= 0) fail(400, 'Adhérent et formule requis.');
        $pStmt = $db->prepare('SELECT * FROM membership_plans WHERE id = ?');
        $pStmt->execute([$planId]);
        $plan = $pStmt->fetch();
        if (!$plan) fail(404, 'Formule introuvable.');

        $pricePaid = isset($b['price_paid']) ? (float)$b['price_paid'] : (float)$plan['price'];
        $dt = DateTimeImmutable::createFromFormat('Y-m-d', $startDate);
        if (!$dt) fail(400, 'Date de début invalide (format YYYY-MM-DD).');
        $endDate = $dt->modify('+' . (int)$plan['duration_days'] . ' days')->format('Y-m-d');
        $status = ($endDate < date('Y-m-d')) ? 'expired' : 'active';

        $db->beginTransaction();
        $ins = $db->prepare('INSERT INTO memberships (member_id, plan_id, start_date, end_date, price_paid, status, created_by) VALUES (?, ?, ?, ?, ?, ?, ?)');
        $ins->execute([$memberId, $planId, $startDate, $endDate, $pricePaid, $status, $authUser['id']]);
        $msId = (int)$db->lastInsertId();

        if ($recordPayment && $pricePaid > 0) {
            $pay = $db->prepare('INSERT INTO payments (membership_id, member_id, amount, method, recorded_by) VALUES (?, ?, ?, ?, ?)');
            $pay->execute([$msId, $memberId, $pricePaid, $methodPay, $authUser['id']]);
        }
        $db->commit();
        ok(['id' => $msId, 'end_date' => $endDate, 'status' => $status], 'Abonnement créé.');
    }

    if ($method === 'PUT') {
        $b = getJsonBody();
        $id = (int)($b['id'] ?? 0);
        $status = (string)($b['status'] ?? '');
        if ($id <= 0 || !in_array($status, ['active', 'expired', 'frozen', 'cancelled'], true)) {
            fail(400, 'ID ou statut invalide.');
        }
        $stmt = $db->prepare('UPDATE memberships SET status = ? WHERE id = ?');
        $stmt->execute([$status, $id]);
        ok(['id' => $id, 'status' => $status], 'Statut de l\'abonnement mis à jour.');
    }

    fail(405, 'Méthode non autorisée.');
}

function handlePayments(PDO $db, array $authUser): void {
    $params = [];
    $where = [];
    if ($authUser['role'] === 'member') {
        $where[] = 'py.member_id = ?';
        $params[] = $authUser['id'];
    } elseif (!empty($_GET['member_id'])) {
        $where[] = 'py.member_id = ?';
        $params[] = (int)$_GET['member_id'];
    }
    $payMethod = trim((string)($_GET['method'] ?? ''));
    if ($payMethod !== '' && $payMethod !== 'all') {
        $where[] = 'py.method = ?';
        $params[] = $payMethod;
    }
    $sql = "SELECT py.id, py.membership_id, py.member_id,
                   CONCAT(u.first_name, ' ', u.last_name) AS member_name,
                   COALESCE(p.name, '-') AS plan_name,
                   py.amount, py.method, py.paid_at,
                   COALESCE(CONCAT(rec.first_name, ' ', rec.last_name), '-') AS recorded_by_name
            FROM payments py
            JOIN users u ON u.id = py.member_id
            LEFT JOIN memberships ms ON ms.id = py.membership_id
            LEFT JOIN membership_plans p ON p.id = ms.plan_id
            LEFT JOIN users rec ON rec.id = py.recorded_by";
    if ($where) $sql .= ' WHERE ' . implode(' AND ', $where);
    $sql .= ' ORDER BY py.paid_at DESC';
    $stmt = $db->prepare($sql);
    $stmt->execute($params);
    ok($stmt->fetchAll());
}

function handleSessions(PDO $db, string $method, array $authUser): void {
    if ($method === 'GET') {
        $q = trim((string)($_GET['q'] ?? ''));
        $type = trim((string)($_GET['type'] ?? ''));
        $upcomingOnly = isset($_GET['upcoming']) && $_GET['upcoming'] === '1';

        $where = [];
        $params = [];
        if ($q !== '') {
            $where[] = '(s.sport LIKE ? OR s.room LIKE ? OR u.first_name LIKE ? OR u.last_name LIKE ?)';
            $like = "%{$q}%";
            array_push($params, $like, $like, $like, $like);
        }
        if ($type !== '' && $type !== 'all') {
            $where[] = 's.type = ?';
            $params[] = $type;
        }
        if ($upcomingOnly) {
            $where[] = "s.session_date >= CURDATE() AND s.status = 'scheduled'";
        }

        $sql = "SELECT s.id, s.sport, s.coach_id,
                       TRIM(CONCAT(COALESCE(u.first_name, ''), ' ', COALESCE(u.last_name, ''))) AS coach_name,
                       s.session_date, s.session_time, s.duration_minutes, s.room, s.type, s.capacity, s.status,
                       (SELECT COUNT(*) FROM reservations r WHERE r.session_id = s.id AND r.status IN ('confirmed', 'attended')) AS booked_count,
                       (SELECT r.id FROM reservations r WHERE r.session_id = s.id AND r.member_id = ? AND r.status = 'confirmed' LIMIT 1) AS my_reservation_id
                FROM sessions s
                LEFT JOIN users u ON u.id = s.coach_id";
        array_unshift($params, $authUser['id']);
        if ($where) $sql .= ' WHERE ' . implode(' AND ', $where);
        $sql .= ' ORDER BY s.session_date ASC, s.session_time ASC';
        $stmt = $db->prepare($sql);
        $stmt->execute($params);
        $rows = $stmt->fetchAll();
        foreach ($rows as &$r) {
            $r['id'] = (int)$r['id'];
            $r['capacity'] = (int)$r['capacity'];
            $r['booked_count'] = (int)$r['booked_count'];
            $r['is_full'] = $r['booked_count'] >= $r['capacity'];
        }
        ok($rows);
    }

    requireRole($authUser, ['admin', 'employee']);

    if ($method === 'POST') {
        $b = getJsonBody();
        $sport = trim((string)($b['sport'] ?? ''));
        $date = trim((string)($b['session_date'] ?? ''));
        $time = trim((string)($b['session_time'] ?? ''));
        $type = (string)($b['type'] ?? 'collective');
        $capacity = ($type === 'individuelle') ? 1 : max(1, (int)($b['capacity'] ?? 10));
        $coachId = !empty($b['coach_id']) ? (int)$b['coach_id'] : null;
        if ($sport === '' || $date === '' || $time === '') {
            fail(400, 'Sport, date et heure sont requis.');
        }
        $stmt = $db->prepare('INSERT INTO sessions (sport, coach_id, session_date, session_time, duration_minutes, room, type, capacity, status) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)');
        $stmt->execute([
            $sport,
            $coachId,
            $date,
            $time,
            max(15, (int)($b['duration_minutes'] ?? 60)),
            trim((string)($b['room'] ?? 'Salle Principale')),
            $type,
            $capacity,
            (string)($b['status'] ?? 'scheduled'),
        ]);
        ok(['id' => (int)$db->lastInsertId()], 'Séance ajoutée.');
    }

    if ($method === 'PUT') {
        $b = getJsonBody();
        $id = (int)($b['id'] ?? 0);
        if ($id <= 0) fail(400, 'ID séance invalide.');
        $type = (string)($b['type'] ?? 'collective');
        $capacity = ($type === 'individuelle') ? 1 : max(1, (int)($b['capacity'] ?? 10));
        $coachId = !empty($b['coach_id']) ? (int)$b['coach_id'] : null;
        $stmt = $db->prepare('UPDATE sessions SET sport = ?, coach_id = ?, session_date = ?, session_time = ?, duration_minutes = ?, room = ?, type = ?, capacity = ?, status = ? WHERE id = ?');
        $stmt->execute([
            trim((string)($b['sport'] ?? '')),
            $coachId,
            trim((string)($b['session_date'] ?? '')),
            trim((string)($b['session_time'] ?? '')),
            max(15, (int)($b['duration_minutes'] ?? 60)),
            trim((string)($b['room'] ?? 'Salle Principale')),
            $type,
            $capacity,
            (string)($b['status'] ?? 'scheduled'),
            $id,
        ]);
        ok(['id' => $id], 'Séance mise à jour.');
    }

    if ($method === 'DELETE') {
        $id = (int)($_GET['id'] ?? 0);
        if ($id <= 0) fail(400, 'ID séance invalide.');
        $stmt = $db->prepare('DELETE FROM sessions WHERE id = ?');
        $stmt->execute([$id]);
        ok(null, 'Séance supprimée.');
    }

    fail(405, 'Méthode non autorisée.');
}

function handleReservations(PDO $db, string $method, array $authUser): void {
    if ($method === 'GET') {
        $params = [];
        $where = [];
        if ($authUser['role'] === 'member') {
            $where[] = 'r.member_id = ?';
            $params[] = $authUser['id'];
        } else {
            if (!empty($_GET['member_id'])) {
                $where[] = 'r.member_id = ?';
                $params[] = (int)$_GET['member_id'];
            }
            if (!empty($_GET['session_id'])) {
                $where[] = 'r.session_id = ?';
                $params[] = (int)$_GET['session_id'];
            }
        }
        $status = trim((string)($_GET['status'] ?? ''));
        if ($status !== '' && $status !== 'all') {
            $where[] = 'r.status = ?';
            $params[] = $status;
        }
        $sql = "SELECT r.id, r.member_id, CONCAT(u.first_name, ' ', u.last_name) AS member_name,
                       r.session_id, s.sport, s.session_date, s.session_time, s.room, s.type,
                       r.reserved_at, r.status
                FROM reservations r
                JOIN users u ON u.id = r.member_id
                JOIN sessions s ON s.id = r.session_id";
        if ($where) $sql .= ' WHERE ' . implode(' AND ', $where);
        $sql .= ' ORDER BY s.session_date DESC, s.session_time DESC, r.id DESC';
        $stmt = $db->prepare($sql);
        $stmt->execute($params);
        ok($stmt->fetchAll());
    }

    if ($method === 'POST') {
        $b = getJsonBody();
        $memberId = ($authUser['role'] === 'member') ? $authUser['id'] : (int)($b['member_id'] ?? 0);
        $sessionId = (int)($b['session_id'] ?? 0);
        if ($memberId <= 0 || $sessionId <= 0) fail(400, 'Adhérent et séance requis.');

        // If member self-enrolls, require an active membership
        if ($authUser['role'] === 'member') {
            $ms = $db->prepare("SELECT COUNT(*) FROM memberships WHERE member_id = ? AND status = 'active' AND end_date >= CURDATE()");
            $ms->execute([$memberId]);
            if ((int)$ms->fetchColumn() === 0) {
                fail(403, 'Votre abonnement n\'est pas actif. Veuillez le renouveler à l\'accueil.');
            }
        }

        $sStmt = $db->prepare('SELECT * FROM sessions WHERE id = ?');
        $sStmt->execute([$sessionId]);
        $session = $sStmt->fetch();
        if (!$session) fail(404, 'Séance introuvable.');
        if ($session['status'] !== 'scheduled') fail(400, 'Cette séance n\'est plus ouverte aux réservations.');

        // Check existing reservation (reactivate if previously cancelled)
        $ex = $db->prepare('SELECT id, status FROM reservations WHERE member_id = ? AND session_id = ?');
        $ex->execute([$memberId, $sessionId]);
        $existing = $ex->fetch();
        if ($existing && $existing['status'] !== 'cancelled') {
            fail(409, 'Cet adhérent est déjà inscrit à cette séance.');
        }

        $cntStmt = $db->prepare("SELECT COUNT(*) FROM reservations WHERE session_id = ? AND status IN ('confirmed', 'attended')");
        $cntStmt->execute([$sessionId]);
        $booked = (int)$cntStmt->fetchColumn();
        if ($booked >= (int)$session['capacity']) {
            fail(409, 'Séance complète.');
        }

        if ($existing) {
            $upd = $db->prepare("UPDATE reservations SET status = 'confirmed', reserved_at = NOW() WHERE id = ?");
            $upd->execute([(int)$existing['id']]);
            ok(['id' => (int)$existing['id']], 'Réservation confirmée.');
        }

        $ins = $db->prepare("INSERT INTO reservations (member_id, session_id, status) VALUES (?, ?, 'confirmed')");
        $ins->execute([$memberId, $sessionId]);
        ok(['id' => (int)$db->lastInsertId()], 'Réservation ajoutée.');
    }

    if ($method === 'PUT') {
        requireRole($authUser, ['admin', 'employee']);
        $b = getJsonBody();
        $id = (int)($b['id'] ?? 0);
        $status = (string)($b['status'] ?? '');
        if ($id <= 0 || !in_array($status, ['confirmed', 'cancelled', 'attended', 'no_show'], true)) {
            fail(400, 'ID ou statut invalide.');
        }
        $stmt = $db->prepare('UPDATE reservations SET status = ? WHERE id = ?');
        $stmt->execute([$status, $id]);
        ok(['id' => $id, 'status' => $status], 'Statut de la réservation mis à jour.');
    }

    if ($method === 'DELETE') {
        $id = (int)($_GET['id'] ?? 0);
        if ($id <= 0) fail(400, 'ID réservation invalide.');
        if ($authUser['role'] === 'member') {
            $stmt = $db->prepare("UPDATE reservations SET status = 'cancelled' WHERE id = ? AND member_id = ?");
            $stmt->execute([$id, $authUser['id']]);
            if ($stmt->rowCount() === 0) fail(404, 'Réservation introuvable.');
            ok(null, 'Réservation annulée.');
        } else {
            $stmt = $db->prepare('DELETE FROM reservations WHERE id = ?');
            $stmt->execute([$id]);
            if ($stmt->rowCount() === 0) fail(404, 'Réservation introuvable.');
            ok(null, 'Réservation supprimée.');
        }
    }

    fail(405, 'Méthode non autorisée.');
}
