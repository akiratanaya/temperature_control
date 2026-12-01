#pragma once

#include "system_types.h"

// Inisialisasi WiFi Access Point, mDNS, dan Web Server
void initWebInterface();

// Memproses request HTTP dari browser (dipanggil berkala pada task jaringan)
void handleWebInterface();
