<?php
declare(strict_types=1);

// ============================================================
// Club Sportif API Configuration (XAMPP MariaDB / MySQL)
// ============================================================

const DB_HOST = '127.0.0.1';
const DB_PORT = '3306';
const DB_NAME = 'club_sportif';
const DB_USER = 'root';
const DB_PASS = '';
const TOKEN_TTL_HOURS = 24;

function sendHeaders(): void {
    header('Content-Type: application/json; charset=utf-8');
    header('Access-Control-Allow-Origin: *');
    header('Access-Control-Allow-Headers: Content-Type, Authorization');
    header('Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS');
    if (($_SERVER['REQUEST_METHOD'] ?? '') === 'OPTIONS') {
        http_response_code(204);
        exit;
    }
}

function respond(int $status, array $payload): void {
    http_response_code($status);
    echo json_encode($payload, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
    exit;
}

function ok(mixed $data = null, string $message = ''): void {
    $res = ['ok' => true, 'data' => $data];
    if ($message !== '') {
        $res['message'] = $message;
    }
    respond(200, $res);
}

function fail(int $status, string $error): void {
    respond($status, ['ok' => false, 'error' => $error]);
}

function getDb(): PDO {
    static $pdo = null;
    if ($pdo instanceof PDO) {
        return $pdo;
    }
    $dsn = 'mysql:host=' . DB_HOST . ';port=' . DB_PORT . ';dbname=' . DB_NAME . ';charset=utf8mb4';
    try {
        $pdo = new PDO($dsn, DB_USER, DB_PASS, [
            PDO::ATTR_ERRMODE            => PDO::ERRMODE_EXCEPTION,
            PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
            PDO::ATTR_EMULATE_PREPARES   => false,
        ]);
    } catch (PDOException $e) {
        error_log('[club_api] DB connection error: ' . $e->getMessage());
        fail(500, 'Service de base de données indisponible.');
    }
    return $pdo;
}

function getJsonBody(): array {
    $raw = file_get_contents('php://input');
    if ($raw === false || trim($raw) === '') {
        return [];
    }
    $decoded = json_decode($raw, true);
    if (!is_array($decoded)) {
        fail(400, 'Corps JSON invalide.');
    }
    return $decoded;
}

function getBearerToken(): ?string {
    $header = $_SERVER['HTTP_AUTHORIZATION'] ?? '';
    if ($header === '' && function_exists('apache_request_headers')) {
        $headers = apache_request_headers();
        foreach ($headers as $k => $v) {
            if (strcasecmp($k, 'Authorization') === 0) {
                $header = $v;
                break;
            }
        }
    }
    if (preg_match('/^Bearer\s+([a-f0-9]{64})$/i', trim($header), $m)) {
        return $m[1];
    }
    return null;
}

function requireAuth(): array {
    $token = getBearerToken();
    if ($token === null) {
        fail(401, 'Session expirée ou non authentifiée. Veuillez vous reconnecter.');
    }
    $db = getDb();
    $stmt = $db->prepare(
        'SELECT u.id, u.username, u.email, u.role, u.first_name, u.last_name, u.phone, u.is_active
         FROM auth_tokens t
         JOIN users u ON u.id = t.user_id
         WHERE t.token = ? AND t.expires_at > NOW()'
    );
    $stmt->execute([$token]);
    $user = $stmt->fetch();
    if (!$user || (int)$user['is_active'] !== 1) {
        fail(401, 'Jeton invalide ou compte désactivé.');
    }
    $user['id'] = (int)$user['id'];
    $user['is_active'] = (int)$user['is_active'];
    $user['token'] = $token;
    return $user;
}

function requireRole(array $user, array $allowedRoles): void {
    if (!in_array($user['role'], $allowedRoles, true)) {
        fail(403, 'Accès refusé pour votre rôle.');
    }
}

function refreshExpiredMemberships(PDO $db): void {
    $db->exec("UPDATE memberships SET status = 'expired' WHERE status = 'active' AND end_date < CURDATE()");
}
