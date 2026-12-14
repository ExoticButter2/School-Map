#include "WebuntisErrorHandler.h"
#include "Secrets.h"
#include "WebuntisHandler.h"

bool HandleAuthenticationError(JsonDocument jsonToCheck) // cookies can expire
{
    if (jsonToCheck["error"]["code"] == -8509) // not authenticated
    {
        if (!AuthenticateUntis(Webuntis_User, Webuntis_Password))
        {
            Serial.println("Failed to handle authentication error");
            return false;
        }

        Serial.println("Handled authentication error");
    }

    return true;
}