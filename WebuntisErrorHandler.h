#ifndef WEBUNTIS_ERROR_HANDLER
#define WEBUNTIS_ERROR_HANDLER

enum AuthenticationErrorHandleResult 
{
    SUCCESSFULLY_HANDLED,
    FAILED,
    NOTHING_TO_HANDLE
};

#include <ArduinoJson.h>

AuthenticationErrorHandleResult HandleAuthenticationError(JsonDocument jsonToCheck);

#endif