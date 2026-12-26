// Your modem or network, for FuotaTracegale. Each function says what it must do.
// A finished one to look at: 03_port_sim7600.
#pragma once

// Called once, from setup(): switch your modem on, open its serial port, wait for the network.
static void my_begin(void) {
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
//   fuota_pem("CERTIFICATE", credentials->ca, credentials->ca_length, text, sizeof(text));
//   fuota_pem("PRIVATE KEY", credentials->key, credentials->key_length, text, sizeof(text));
static bool my_connect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
  // TODO
  return false;
}

// Sends all `length` bytes. They can have any value, also 0, so this is no text.
static bool my_send(const uint8_t *data, uint32_t length) {
  // TODO
  return false;
}

// Puts what has come into `data`, at most `size` bytes, and returns how many. It does not wait:
//   0    nothing is there yet
//   -1   the connection is closed
static int my_receive(uint8_t *data, uint32_t size) {
  // TODO
  return -1;
}

// Closes the connection. Also called when it is broken already, or was never open.
static void my_disconnect(void) {
  // TODO
}

// Restarts the modem and waits until it has its network again. Called when an answer never came.
// If you cannot restart it, delete this and write NULL below.
static void my_restart(void) {
  // TODO
}

static const struct fuota_port my_port = {my_connect, my_send, my_receive, my_disconnect, my_restart, "My modem 1.0"};
