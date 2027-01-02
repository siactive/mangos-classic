-- Milestone M2A: Persistent Bot Profiles, Social Graph, Episodic Memory & Autonomous Guild Culture
-- Target database: classiccharacters (idempotent; also auto-ensured at boot by BotSocialMgr::Init())

CREATE TABLE IF NOT EXISTS `ai_playerbot_profile` (
    `guid`              INT UNSIGNED NOT NULL,
    `archetype`         TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `typing_style`      TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `vibe`              TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `playstyle_flags`   SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `guild_role`        TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `current_goal`      VARCHAR(128) NOT NULL DEFAULT '',
    `mood`              TINYINT NOT NULL DEFAULT 0,
    `dungeons_cleared`  INT UNSIGNED NOT NULL DEFAULT 0,
    `raids_cleared`     INT UNSIGNED NOT NULL DEFAULT 0,
    `pvp_kills_tracked` INT UNSIGNED NOT NULL DEFAULT 0,
    `duels_won`         INT UNSIGNED NOT NULL DEFAULT 0,
    `trades_completed`  INT UNSIGNED NOT NULL DEFAULT 0,
    `updated_at`        BIGINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `ai_playerbot_social` (
    `bot_guid`            INT UNSIGNED NOT NULL,
    `other_guid`          INT UNSIGNED NOT NULL,
    `affinity`            SMALLINT NOT NULL DEFAULT 0,
    `flags`               TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `shared_dungeons`     SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `shared_trades`       SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `pvp_encounters`      SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `last_interaction_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `last_context`        VARCHAR(96) NOT NULL DEFAULT '',
    PRIMARY KEY (`bot_guid`, `other_guid`),
    KEY `idx_bot_affinity` (`bot_guid`, `affinity`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `ai_playerbot_memory` (
    `id`         BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    `bot_guid`   INT UNSIGNED NOT NULL,
    `other_guid` INT UNSIGNED NOT NULL DEFAULT 0,
    `kind`       TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `importance` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `summary`    VARCHAR(180) NOT NULL DEFAULT '',
    `created_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`id`),
    KEY `idx_bot_time` (`bot_guid`, `created_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `ai_playerbot_guild_culture` (
    `guild_id`            INT UNSIGNED NOT NULL,
    `identity`            TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `motd_updated_at`     BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `next_event_at`       BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `active_event_kind`   TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `active_event_target` INT NOT NULL DEFAULT 0,
    `active_event_label`  VARCHAR(96) NOT NULL DEFAULT '',
    `updated_at`          BIGINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`guild_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
