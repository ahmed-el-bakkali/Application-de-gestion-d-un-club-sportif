-- ============================================================
-- Club Sportif - MariaDB / MySQL Schema & Seed Data (XAMPP)
-- Import via phpMyAdmin (http://localhost/phpmyadmin)
-- ============================================================

CREATE DATABASE IF NOT EXISTS `club_sportif`
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE `club_sportif`;

SET FOREIGN_KEY_CHECKS = 0;
DROP TABLE IF EXISTS `payments`;
DROP TABLE IF EXISTS `reservations`;
DROP TABLE IF EXISTS `memberships`;
DROP TABLE IF EXISTS `membership_plans`;
DROP TABLE IF EXISTS `sessions`;
DROP TABLE IF EXISTS `auth_tokens`;
DROP TABLE IF EXISTS `members`;
DROP TABLE IF EXISTS `employees`;
DROP TABLE IF EXISTS `users`;
SET FOREIGN_KEY_CHECKS = 1;

-- ------------------------------------------------------------
-- 1. Unified Users table (Admin, Employee, Member)
-- ------------------------------------------------------------
CREATE TABLE `users` (
    `id`            INT AUTO_INCREMENT PRIMARY KEY,
    `username`      VARCHAR(50) NOT NULL UNIQUE,
    `email`         VARCHAR(120) DEFAULT NULL UNIQUE,
    `password_hash` VARCHAR(255) NOT NULL,
    `role`          ENUM('admin', 'employee', 'member') NOT NULL,
    `first_name`    VARCHAR(60) NOT NULL,
    `last_name`     VARCHAR(60) NOT NULL,
    `phone`         VARCHAR(30) DEFAULT NULL,
    `is_active`     TINYINT(1) NOT NULL DEFAULT 1,
    `created_at`    DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 2. Employees extension table (1-to-1 with users)
-- ------------------------------------------------------------
CREATE TABLE `employees` (
    `user_id`   INT PRIMARY KEY,
    `position`  VARCHAR(80) NOT NULL DEFAULT 'Agent d''accueil',
    `hire_date` DATE NOT NULL,
    `salary`    DECIMAL(10, 2) NOT NULL DEFAULT 0.00,
    `status`    ENUM('active', 'on_leave', 'terminated') NOT NULL DEFAULT 'active',
    CONSTRAINT `fk_employees_user`
        FOREIGN KEY (`user_id`) REFERENCES `users`(`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 3. Members extension table (maps to Adherent)
-- ------------------------------------------------------------
CREATE TABLE `members` (
    `user_id`           INT PRIMARY KEY,
    `age`               INT DEFAULT NULL,
    `date_of_birth`     DATE DEFAULT NULL,
    `registration_date` DATE NOT NULL,
    `emergency_contact` VARCHAR(120) DEFAULT NULL,
    CONSTRAINT `fk_members_user`
        FOREIGN KEY (`user_id`) REFERENCES `users`(`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 4. Membership Plans (reusable subscription templates)
-- ------------------------------------------------------------
CREATE TABLE `membership_plans` (
    `id`            INT AUTO_INCREMENT PRIMARY KEY,
    `name`          VARCHAR(80) NOT NULL,
    `duration_days` INT NOT NULL,
    `price`         DECIMAL(10, 2) NOT NULL,
    `description`   VARCHAR(255) DEFAULT NULL,
    `is_active`     TINYINT(1) NOT NULL DEFAULT 1
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 5. Memberships (subscription history per member)
-- ------------------------------------------------------------
CREATE TABLE `memberships` (
    `id`         INT AUTO_INCREMENT PRIMARY KEY,
    `member_id`  INT NOT NULL,
    `plan_id`    INT NOT NULL,
    `start_date` DATE NOT NULL,
    `end_date`   DATE NOT NULL,
    `price_paid` DECIMAL(10, 2) NOT NULL,
    `status`     ENUM('active', 'expired', 'frozen', 'cancelled') NOT NULL DEFAULT 'active',
    `created_by` INT DEFAULT NULL,
    `created_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX `idx_memberships_member` (`member_id`),
    INDEX `idx_memberships_status` (`status`, `end_date`),
    CONSTRAINT `fk_memberships_member`
        FOREIGN KEY (`member_id`) REFERENCES `members`(`user_id`) ON DELETE CASCADE,
    CONSTRAINT `fk_memberships_plan`
        FOREIGN KEY (`plan_id`) REFERENCES `membership_plans`(`id`) ON DELETE RESTRICT,
    CONSTRAINT `fk_memberships_creator`
        FOREIGN KEY (`created_by`) REFERENCES `users`(`id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 6. Sessions / Classes (maps to Seance / Collective / Individuelle)
-- ------------------------------------------------------------
CREATE TABLE `sessions` (
    `id`               INT AUTO_INCREMENT PRIMARY KEY,
    `sport`            VARCHAR(80) NOT NULL,
    `coach_id`         INT DEFAULT NULL,
    `session_date`     DATE NOT NULL,
    `session_time`     TIME NOT NULL,
    `duration_minutes` INT NOT NULL DEFAULT 60,
    `room`             VARCHAR(60) DEFAULT 'Salle Principale',
    `type`             ENUM('collective', 'individuelle') NOT NULL DEFAULT 'collective',
    `capacity`         INT NOT NULL DEFAULT 10,
    `status`           ENUM('scheduled', 'cancelled', 'completed') NOT NULL DEFAULT 'scheduled',
    INDEX `idx_sessions_date` (`session_date`, `session_time`),
    CONSTRAINT `fk_sessions_coach`
        FOREIGN KEY (`coach_id`) REFERENCES `employees`(`user_id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 7. Reservations (maps to Reservation)
-- ------------------------------------------------------------
CREATE TABLE `reservations` (
    `id`          INT AUTO_INCREMENT PRIMARY KEY,
    `member_id`   INT NOT NULL,
    `session_id`  INT NOT NULL,
    `reserved_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `status`      ENUM('confirmed', 'cancelled', 'attended', 'no_show') NOT NULL DEFAULT 'confirmed',
    UNIQUE KEY `uq_member_session` (`member_id`, `session_id`),
    INDEX `idx_reservations_session` (`session_id`, `status`),
    CONSTRAINT `fk_reservations_member`
        FOREIGN KEY (`member_id`) REFERENCES `members`(`user_id`) ON DELETE CASCADE,
    CONSTRAINT `fk_reservations_session`
        FOREIGN KEY (`session_id`) REFERENCES `sessions`(`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 8. Payments (tracks subscription payments)
-- ------------------------------------------------------------
CREATE TABLE `payments` (
    `id`            INT AUTO_INCREMENT PRIMARY KEY,
    `membership_id` INT DEFAULT NULL,
    `member_id`     INT NOT NULL,
    `amount`        DECIMAL(10, 2) NOT NULL,
    `method`        ENUM('cash', 'card', 'transfer') NOT NULL DEFAULT 'cash',
    `paid_at`       DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `recorded_by`   INT DEFAULT NULL,
    INDEX `idx_payments_member` (`member_id`),
    CONSTRAINT `fk_payments_membership`
        FOREIGN KEY (`membership_id`) REFERENCES `memberships`(`id`) ON DELETE SET NULL,
    CONSTRAINT `fk_payments_member`
        FOREIGN KEY (`member_id`) REFERENCES `members`(`user_id`) ON DELETE CASCADE,
    CONSTRAINT `fk_payments_recorder`
        FOREIGN KEY (`recorded_by`) REFERENCES `users`(`id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- 9. Auth tokens (Bearer tokens for the Qt desktop app)
-- ------------------------------------------------------------
CREATE TABLE `auth_tokens` (
    `token`      VARCHAR(64) PRIMARY KEY,
    `user_id`    INT NOT NULL,
    `expires_at` DATETIME NOT NULL,
    `created_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX `idx_tokens_user` (`user_id`),
    CONSTRAINT `fk_tokens_user`
        FOREIGN KEY (`user_id`) REFERENCES `users`(`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ============================================================
-- SEED DATA
-- Default passwords:
--   admin       -> admin123
--   employee    -> emp123
--   coach_karim -> emp123
--   members     -> member123
-- ============================================================

-- Users (IDs 1..3 = staff, IDs 4..9 = members from original adherents.csv)
INSERT INTO `users` (`id`, `username`, `email`, `password_hash`, `role`, `first_name`, `last_name`, `phone`, `is_active`) VALUES
(1, 'admin',       'admin@clubsportif.ma',   '$2y$10$L7Gn9JmeiV9Ohv5x.OndRu9fQMV/YtEnrNphvlNEvgmujUgRznN6q', 'admin',    'Ahmed',   'Directeur', '0600000001', 1),
(2, 'employee',    'accueil@clubsportif.ma', '$2y$10$dW99qOhTDw5jwZSm.WMp5eZaakRLIC9jR/ST09wnELug13ohBd1ke', 'employee', 'Nadia',   'Mansouri',  '0600000002', 1),
(3, 'coach_karim', 'karim@clubsportif.ma',   '$2y$10$dW99qOhTDw5jwZSm.WMp5eZaakRLIC9jR/ST09wnELug13ohBd1ke', 'employee', 'Karim',   'Tazi',      '0600000003', 1),
-- Migrated from stockage/adherents.csv:
(4, 'marouan',     'marouan@mail.ma',        '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Marouan', 'Kabo',      '0611000001', 1),
(5, 'salma',       'salma@mail.ma',          '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Salma',   'Bennani',   '0611000002', 1),
(6, 'youssef',     'youssef@mail.ma',        '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Youssef', 'Amrani',    '0611000003', 1),
(7, 'sami',        'sami@mail.ma',           '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Sami',    'Pouhi',     '0611000004', 1),
(8, 'sara',        'sara@mail.ma',           '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Sara',    'Adnan',     '0611000005', 1),
(9, 'haytham',     'haytham@mail.ma',        '$2y$10$l6fohg4oMQe9CLkwdTDblOajZqJ/7TzJPdWpyYqefzcHWBT47Oc9e', 'member',   'Haytham', 'Lahmaya',   '0611000006', 1);

-- Employees
INSERT INTO `employees` (`user_id`, `position`, `hire_date`, `salary`, `status`) VALUES
(2, 'Agent d''accueil', '2025-09-01', 5500.00, 'active'),
(3, 'Coach sportif',    '2025-03-15', 7200.00, 'active');

-- Members (migrated from adherents.csv)
INSERT INTO `members` (`user_id`, `age`, `registration_date`, `emergency_contact`) VALUES
(4, 23, '2026-12-12', '0622000001'),
(5, 25, '2026-12-12', '0622000002'),
(6, 21, '2026-12-12', '0622000003'),
(7, 22, '2002-04-12', '0622000004'),
(8, 22, '2026-05-12', '0622000005'),
(9, 20, '2026-12-16', '0622000006');

-- Membership Plans
INSERT INTO `membership_plans` (`id`, `name`, `duration_days`, `price`, `description`, `is_active`) VALUES
(1, 'Mensuel',     30,  250.00,  'Accès illimité au club et aux cours collectifs pendant 1 mois.', 1),
(2, 'Trimestriel', 90,  650.00,  'Formule 3 mois avec tarif avantageux.', 1),
(3, 'Annuel',      365, 2200.00, 'Accès complet pendant 12 mois + 2 séances individuelles.', 1),
(4, 'Étudiant',    30,  180.00,  'Tarif réduit pour étudiants sur présentation de la carte.', 1);

-- Memberships (includes past + active so history views are populated)
INSERT INTO `memberships` (`id`, `member_id`, `plan_id`, `start_date`, `end_date`, `price_paid`, `status`, `created_by`) VALUES
(1, 5, 1, DATE_SUB(CURDATE(), INTERVAL 65 DAY), DATE_SUB(CURDATE(), INTERVAL 35 DAY), 250.00,  'expired', 2),
(2, 5, 2, DATE_SUB(CURDATE(), INTERVAL 10 DAY), DATE_ADD(CURDATE(), INTERVAL 80 DAY), 650.00,  'active',  2),
(3, 4, 1, DATE_SUB(CURDATE(), INTERVAL 26 DAY), DATE_ADD(CURDATE(), INTERVAL 4 DAY),  250.00,  'active',  2),
(4, 6, 3, DATE_SUB(CURDATE(), INTERVAL 30 DAY), DATE_ADD(CURDATE(), INTERVAL 335 DAY),2200.00, 'active',  1),
(5, 7, 4, DATE_SUB(CURDATE(), INTERVAL 40 DAY), DATE_SUB(CURDATE(), INTERVAL 10 DAY), 180.00,  'expired', 2),
(6, 8, 2, DATE_SUB(CURDATE(), INTERVAL 15 DAY), DATE_ADD(CURDATE(), INTERVAL 75 DAY), 650.00,  'active',  2),
(7, 9, 4, DATE_SUB(CURDATE(), INTERVAL 5 DAY),  DATE_ADD(CURDATE(), INTERVAL 25 DAY), 180.00,  'active',  2);

-- Payments
INSERT INTO `payments` (`membership_id`, `member_id`, `amount`, `method`, `paid_at`, `recorded_by`) VALUES
(1, 5, 250.00,  'cash',     DATE_SUB(NOW(), INTERVAL 65 DAY), 2),
(2, 5, 650.00,  'card',     DATE_SUB(NOW(), INTERVAL 10 DAY), 2),
(3, 4, 250.00,  'cash',     DATE_SUB(NOW(), INTERVAL 26 DAY), 2),
(4, 6, 2200.00, 'transfer', DATE_SUB(NOW(), INTERVAL 30 DAY), 1),
(5, 7, 180.00,  'cash',     DATE_SUB(NOW(), INTERVAL 40 DAY), 2),
(6, 8, 650.00,  'card',     DATE_SUB(NOW(), INTERVAL 15 DAY), 2),
(7, 9, 180.00,  'cash',     DATE_SUB(NOW(), INTERVAL 5 DAY),  2);

-- Sessions (1..5 migrated from stockage/seances.csv, with typo 16/12/2.26 fixed to 2026-12-16)
INSERT INTO `sessions` (`id`, `sport`, `coach_id`, `session_date`, `session_time`, `duration_minutes`, `room`, `type`, `capacity`, `status`) VALUES
(1, 'Football',    3, DATE_ADD(CURDATE(), INTERVAL 1 DAY), '18:00:00', 90, 'Terrain A',     'collective',   22, 'scheduled'),
(2, 'Natation',    3, DATE_ADD(CURDATE(), INTERVAL 2 DAY), '10:30:00', 60, 'Piscine',       'collective',   12, 'scheduled'),
(3, 'Tennis',      3, DATE_ADD(CURDATE(), INTERVAL 3 DAY), '16:30:00', 60, 'Court 1',       'collective',   6,  'scheduled'),
(4, 'Box',         3, DATE_ADD(CURDATE(), INTERVAL 4 DAY), '15:40:00', 60, 'Ring Studio',   'collective',   8,  'scheduled'),
(5, 'Basketball',  3, '2026-12-16',                        '18:00:00', 60, 'Gymnase B',     'collective',   5,  'scheduled'),
(6, 'Musculation', 3, CURDATE(),                           '17:00:00', 60, 'Salle Fitness', 'individuelle', 1,  'scheduled'),
(7, 'Yoga',        3, CURDATE(),                           '19:00:00', 60, 'Studio Zen',    'collective',   15, 'scheduled');

-- Reservations (migrated from stockage/reservations.csv:
--   original adherent 2->user 5 (Salma), 3->user 6 (Youssef), 5->user 8 (Sara))
INSERT INTO `reservations` (`member_id`, `session_id`, `status`) VALUES
(5, 2, 'confirmed'),
(6, 1, 'confirmed'),
(5, 3, 'confirmed'),
(8, 5, 'confirmed'),
(4, 7, 'confirmed');
