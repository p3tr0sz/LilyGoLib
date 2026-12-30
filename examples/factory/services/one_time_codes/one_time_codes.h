/**
 * @file  one_time_codes.h
 * @brief The six to eight digits of an authenticator app: RFC 6238 with HMAC-SHA1, as Google Authenticator, Authy and
 *        1Password show them. All of it is computed here, so the watch and the simulator give the same.
 */
#pragma once

#include <string>

/* Upper and lower case; spaces, line ends, '-' and '=' are ignored. false: another character, nothing, or over 128 bytes. */
bool base32_decode(const std::string &in, std::string &out);

/* The code of a Base32 secret at `epoch`. `out` has room for `digits` characters and the 0. */
bool totp_code(const std::string &secret_b32, long long epoch, int digits, int period, char *out);
