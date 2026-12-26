// Your modem or network, for FuotaTracegale. Each function says what it must do.
// Two finished ones to look at: 01_ethernet and 03_port_sim7600.
#pragma once

// Called once, from setup(): switch your modem on, open its serial port, wait for the network.
static void myBegin(void) {
  // TODO
}

// Opens a TLS 1.2 connection to the server. Returns false if that did not work.
//
//   credentials->ca            the server's certificate must be signed by this one: check it!
//   credentials->certificate   what the server gets to see, so that it knows this board
//   credentials->key           the secret that belongs to the certificate
//
// They are in DER form. Does your modem want PEM, the form with "-----BEGIN CERTIFICATE-----"?
//   static char text[2048];
//   fuota_pem("CERTIFICATE", credentials->ca, credentials->caLength, text, sizeof(text));
//   fuota_pem("PRIVATE KEY", credentials->key, credentials->keyLength, text, sizeof(text));
static bool myConnect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
  // TODO
  return false;
}

// Sends all `length` bytes. They can have any value, also 0, so this is no text.
static bool mySend(const uint8_t *data, uint32_t length) {
  // TODO
  return false;
}

// Puts what has come into `data`, at most `size` bytes, and returns how many. It does not wait:
//   0    nothing is there yet
//   -1   the connection is closed
static int myReceive(uint8_t *data, uint32_t size) {
  // TODO
  return -1;
}

// Closes the connection. Also called when it is broken already, or was never open.
static void myDisconnect(void) {
  // TODO
}

// Restarts the modem and waits until it has its network again. Called when an answer never came.
// If you cannot restart it, delete this and write NULL below.
static void myRestart(void) {
  // TODO
}

static const struct fuota_port myPort = {myConnect, mySend, myReceive, myDisconnect, myRestart};
