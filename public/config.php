<?php

declare(strict_types=1);

date_default_timezone_set('Asia/Jakarta');

/**
 * Load application configuration from public/config.local.php or environment variables.
 *
 * @return array{db: array{host: string, user: string, password: string, name: string, port: int}, api_key: string}
 */
function loadAppConfig(): array
{
    $rawConfig = [];
    $localConfigPath = __DIR__ . '/config.local.php';
    if (is_file($localConfigPath)) {
        $loaded = require $localConfigPath;
        if (is_array($loaded)) {
            $rawConfig = $loaded;
        }
    }

    $rawDb = isset($rawConfig['db']) && is_array($rawConfig['db']) ? $rawConfig['db'] : [];

    $envHost = getenv('DB_HOST');
    $envUser = getenv('DB_USER');
    $envPass = getenv('DB_PASS');
    $envName = getenv('DB_NAME');
    $envPort = getenv('DB_PORT');
    $envApiKey = getenv('API_KEY');

    return [
        'db' => [
            'host' => (string) ($rawDb['host'] ?? ($envHost !== false ? $envHost : 'localhost')),
            'user' => (string) ($rawDb['user'] ?? ($envUser !== false ? $envUser : '')),
            'password' => (string) ($rawDb['password'] ?? ($envPass !== false ? $envPass : '')),
            'name' => (string) ($rawDb['name'] ?? ($envName !== false ? $envName : '')),
            'port' => (int) ($rawDb['port'] ?? ($envPort !== false ? $envPort : 3306)),
        ],
        'api_key' => (string) ($rawConfig['api_key'] ?? ($envApiKey !== false ? $envApiKey : '')),
    ];
}

/**
 * Create a MySQLi connection or return null on failure (details are logged server-side).
 *
 * @param array{host: string, user: string, password: string, name: string, port: int} $dbConfig
 */
function createDbConnection(array $dbConfig): ?mysqli
{
    mysqli_report(MYSQLI_REPORT_OFF);

    $conn = @new mysqli(
        $dbConfig['host'],
        $dbConfig['user'],
        $dbConfig['password'],
        $dbConfig['name'],
        $dbConfig['port']
    );

    if ($conn->connect_errno !== 0) {
        error_log('Database connection failed: ' . $conn->connect_error);
        return null;
    }

    $conn->set_charset('utf8mb4');
    return $conn;
}
