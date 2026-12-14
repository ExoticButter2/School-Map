#include "WebuntisErrorHandler.h"
#include "Secrets.h"
#include "WebuntisHandler.h"

AuthenticationErrorHandleResult HandleAuthenticationError(JsonDocument jsonToCheck) // cookies can expire
{
    if (jsonToCheck["error"]["code"] == -8509) // not authenticated
    {
        if (!AuthenticateUntis(Webuntis_User, Webuntis_Password))
        {
            Serial.println("Failed to handle authentication error");
            return AuthenticationErrorHandleResult::FAILED;
        }

        AuthenticationErrorHandleResult::SUCCESSFULLY_HANDLED;
        Serial.println("Handled authentication error");
    }

    return AuthenticationErrorHandleResult::NOTHING_TO_HANDLE;
}