#pragma once

#include "Config.h"

namespace secrets {

constexpr WifiCredentials WIFI{.ssid = "your-ssid", .password = "your-password"};
constexpr ServerSettings SERVER{
    .baseUrl = "http://192.168.1.10:5155",
    .mdnsHost = "server.local",
    .port = 5155,
    .deviceId = "door-1",
    .apiKey = "change-me",
};

}
