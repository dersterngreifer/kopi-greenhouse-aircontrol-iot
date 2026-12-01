<?php

declare(strict_types=1);

require_once __DIR__ . '/config.php';

/**
 * Send a JSON response with the given HTTP status code.
 *
 * @param array<string, mixed> $payload
 */
function sendJsonResponse(int $statusCode, array $payload): void
{
    http_response_code($statusCode);
    header('Content-Type: application/json; charset=utf-8');
    $encoded = json_encode($payload, JSON_UNESCAPED_SLASHES);
    echo $encoded !== false ? $encoded : '{"status":"error","message":"JSON encoding failed"}';
}

/**
 * Validate POST parameters id_alat and nilai (accepts numeric 0 / 0.00).
 *
 * @param array<string, mixed> $postData
 * @return array{ok: true, deviceId: int, value: float}|array{ok: false, error: string}
 */
function validateIngestInput(array $postData): array
{
    $rawDeviceId = $postData['id_alat'] ?? null;
    $rawValue = $postData['nilai'] ?? null;

    $deviceId = filter_var($rawDeviceId, FILTER_VALIDATE_INT);
    if ($deviceId === false || $deviceId <= 0) {
        return ['ok' => false, 'error' => 'Invalid id_alat parameter'];
    }

    if (
        $rawValue === null
        || (!is_string($rawValue) && !is_int($rawValue) && !is_float($rawValue))
        || !is_numeric($rawValue)
    ) {
        return ['ok' => false, 'error' => 'Invalid nilai parameter'];
    }

    $value = (float) $rawValue;
    if (!is_finite($value)) {
        return ['ok' => false, 'error' => 'Non-finite nilai parameter'];
    }

    return [
        'ok' => true,
        'deviceId' => $deviceId,
        'value' => $value,
    ];
}

/**
 * Extract the X-API-Key header portably across PHP SAPI environments.
 */
function extractApiKeyHeader(): string
{
    $serverKey = $_SERVER['HTTP_X_API_KEY'] ?? null;
    if (is_string($serverKey) && trim($serverKey) !== '') {
        return trim($serverKey);
    }

    if (function_exists('getallheaders')) {
        $headers = getallheaders();
        if (is_array($headers)) {
            foreach ($headers as $name => $val) {
                if (strcasecmp((string) $name, 'X-API-Key') === 0 && is_string($val)) {
                    return trim($val);
                }
            }
        }
    }

    return '';
}

/**
 * Handle a sensor ingestion POST request for an allowed metric.
 */
function handleSensorIngest(string $metric): void
{
    $allowedSql = [
        'temperature' => 'INSERT INTO `temperature` (`id_alat`, `nilai_temperature`, `created_at`) VALUES (?, ?, ?)',
        'humidity' => 'INSERT INTO `humidity` (`id_alat`, `nilai_humidity`, `created_at`) VALUES (?, ?, ?)',
        'amonia' => 'INSERT INTO `amonia` (`id_alat`, `nilai_amonia`, `created_at`) VALUES (?, ?, ?)',
    ];

    if (!isset($allowedSql[$metric])) {
        error_log('Unsupported metric requested: ' . $metric);
        sendJsonResponse(500, ['status' => 'error', 'message' => 'Internal server error']);
        return;
    }

    $method = $_SERVER['REQUEST_METHOD'] ?? '';
    if ($method !== 'POST') {
        header('Allow: POST');
        sendJsonResponse(405, ['status' => 'error', 'message' => 'Method not allowed']);
        return;
    }

    $config = loadAppConfig();
    $expectedApiKey = trim($config['api_key']);
    if ($expectedApiKey === '') {
        error_log('API_KEY is not configured on the server.');
        sendJsonResponse(500, ['status' => 'error', 'message' => 'Server configuration error']);
        return;
    }

    $providedApiKey = extractApiKeyHeader();
    if ($providedApiKey === '' || !hash_equals($expectedApiKey, $providedApiKey)) {
        sendJsonResponse(401, ['status' => 'error', 'message' => 'Unauthorized']);
        return;
    }

    $validation = validateIngestInput($_POST);
    if (!$validation['ok']) {
        sendJsonResponse(400, ['status' => 'error', 'message' => $validation['error']]);
        return;
    }

    $conn = createDbConnection($config['db']);
    if ($conn === null) {
        sendJsonResponse(500, ['status' => 'error', 'message' => 'Database connection failed']);
        return;
    }

    $stmt = $conn->prepare($allowedSql[$metric]);
    if ($stmt === false) {
        error_log('SQL prepare failed: ' . $conn->error);
        $conn->close();
        sendJsonResponse(500, ['status' => 'error', 'message' => 'Database error']);
        return;
    }

    $deviceId = $validation['deviceId'];
    $value = $validation['value'];
    $date = date('Y-m-d H:i:s');

    $stmt->bind_param('ids', $deviceId, $value, $date);
    $executed = $stmt->execute();

    if (!$executed) {
        error_log('SQL execute failed: ' . $stmt->error);
        $stmt->close();
        $conn->close();
        sendJsonResponse(500, ['status' => 'error', 'message' => 'Failed to save data']);
        return;
    }

    $stmt->close();
    $conn->close();
    sendJsonResponse(200, ['status' => 'success', 'message' => 'Data saved']);
}
