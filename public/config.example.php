<?php

// Copy this file to public/config.local.php and set your database credentials and API_KEY matching the firmware.
// public/config.local.php is ignored by Git.

return [
    'db' => [
        'host' => 'localhost',
        'user' => 'your_db_user',
        'password' => 'your_db_password',
        'name' => 'your_db_name',
        'port' => 3306,
    ],
    'api_key' => 'CHANGE_ME_API_KEY',
];
