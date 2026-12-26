// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Secure connections (TLS 1.2) for FuotaTracegale, over anything that is an Arduino Client: the
// Teensy's own Ethernet, a Wi-Fi module and so on.
//
//   #include <NativeEthernet.h>
//   #include <FuotaTls.h>
//   static EthernetClient network;
//   FuotaTracegale tracegale(fuotaTls(network), TRACEGALE_CONF);
//
// A modem that makes secure connections by itself does not need this.
#pragma once
#include <Client.h>
#include <FuotaPort.h>

// There is only one connection at a time, so also only one network.
const fuota_port &fuotaTls(Client &network);
