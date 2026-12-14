#include "WebuntisHandler.h"
#include <ArduinoJson.h>
#include <TimeHandler.h>
#include <Arduino.h>
#include <Secrets.h>
#include "WebuntisErrorHandler.h"

bool ConnectClientToUntis()
{
    client.setCACert(certificate);

    unsigned long start = millis();

    if (!client.connect(untisURL, 443))
    {
        char errorBuffer[256] = {};
        client.lastError(errorBuffer, sizeof(errorBuffer));

        Serial.printf("Failed after %lu ms\n", millis() - start);
        Serial.printf("Error: %s\n", errorBuffer);

        Serial.println("Failed to connect to Untis");
        return false;
    }
    else
    {
        Serial.printf("Successfully connected to Untis after: %lu ms\n", millis() - start);
        
        return true;
    }
}

bool AuthenticateUntis(String user, String password)
{
    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.printf("Failed to connect to authentication using URL: %s\n", jsonRPCURL.c_str());
        return false;
    }
    else
    {
        Serial.println("Successfully connected to authentication");

        httpClient.addHeader("Content-Type", "application/json");
        JsonDocument authenticationBody;

        authenticationBody["id"] = "request";
        authenticationBody["method"] = "authenticate";
        authenticationBody["params"]["user"] = user;
        authenticationBody["params"]["password"] = password;
        authenticationBody["params"]["client"] = "ESP32S3-SchoolMap";
        authenticationBody["jsonrpc"] = "2.0";

        String requestBody;
        serializeJson(authenticationBody, requestBody);

        int httpResponseCode = httpClient.POST(requestBody);

        if (httpResponseCode > 0)
        {
            Serial.printf("HTTP Response: %d\n", httpResponseCode);
            String response = httpClient.getString();
            JsonDocument responseJson;

            deserializeJson(responseJson, response);

            sessionID = responseJson["result"]["sessionId"].as<String>();
            personType = responseJson["result"]["personType"];
            personID = responseJson["result"]["personId"];

            authenticatedUser = true;

            Serial.printf("Session ID: %s\n", sessionID.c_str());
            Serial.printf("Person Type: %s\n", String(personType).c_str());
            Serial.printf("Person ID: %s\n", String(personID).c_str());
            httpClient.end();

            return true;
        }
        else
        {
            Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
            httpClient.end();

            return false;
        }
    }
}

void LogoutUntis()
{
    if (!IsUserAuthenticated())
        return;

    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.println("Failed to connect to authentication");
    }
    else
    {
        httpClient.addHeader("Cookie", "JSESSIONID=" + sessionID);
        httpClient.addHeader("Content-Type", "application/json");

        JsonDocument logoutBody;

        logoutBody["id"] = "request";
        logoutBody["method"] = "logout";
        logoutBody["params"] = JsonObject();
        logoutBody["jsonrpc"] = "2.0";

        String requestBody;

        serializeJson(logoutBody, requestBody);

        int httpResponseCode = httpClient.POST(requestBody);

        if (httpResponseCode > 0)
        {
            Serial.printf("HTTP Response: %d\n", httpResponseCode);
            sessionID = "";
            authenticatedUser = false;
            Serial.println("Successfully logged out");
        }
        else
        {
            Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
        }
    }
}

JsonDocument GetTimeTableToday()
{
    JsonDocument timetable;

    if (!IsUserAuthenticated())
        return timetable;

    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.println("Failed to connect to untis");
        return timetable;
    }
    else
    {
        struct tm timeInfo;
    
        if (!SetTimeInfo(&timeInfo))
        {
            httpClient.end();
            return timetable;
        }

        char dateBuffer[9];

        snprintf(dateBuffer, 
            sizeof(dateBuffer), 
            "%04d%02d%02d", 
            timeInfo.tm_year + 1900, 
            timeInfo.tm_mon + 1, 
            timeInfo.tm_mday
        );

        String date = String(dateBuffer);
        
        Serial.printf("Current date: %s\n", date.c_str());

        httpClient.addHeader("Content-Type", "application/json");
        httpClient.addHeader("Cookie", "JSESSIONID=" + sessionID);

        JsonDocument requestBody;

        requestBody["id"] = "2";
        requestBody["method"] = "getTimetable";

        JsonObject options = requestBody["params"]["options"].to<JsonObject>();

        options["id"] = String(time(nullptr));
        options["element"]["id"] = personID;
        options["element"]["type"] = personType;
        options["element"]["keyType"] = "id";
        options["startDate"] = date.toInt();
        options["endDate"] = date.toInt();
        requestBody["jsonrpc"] = "2.0";

        String requestString;
        serializeJson(requestBody, requestString);

        Serial.println(requestString);

        int httpResponseCode = httpClient.POST(requestString);

        if (httpResponseCode > 0)
        {
            String responseString = httpClient.getString();
            JsonDocument responseJson;

            deserializeJson(responseJson, responseString);

            timetable = responseJson;

            for (JsonObject period : responseJson["result"].as<JsonArray>())
            {
                Serial.printf("Subject: %s\n", subjectIDToName[period["su"][0]["id"]].c_str());
                Serial.printf("For: %s\n", classIDToName[period["kl"][0]["id"]].c_str());
                Serial.printf("In: %s\n", roomIDToName[period["ro"][0]["id"]].c_str());
                Serial.printf("From: %d\n", period["startTime"].as<int>());
                Serial.printf("To: %d\n", period["endTime"].as<int>());
            }

            AuthenticationErrorHandleResult result = HandleAuthenticationError(responseJson);

            if (result == AuthenticationErrorHandleResult::SUCCESSFULLY_HANDLED)
            {
                timetable = GetTimeTableToday();

                httpClient.end();
                return timetable;
            }
            else if (result == AuthenticationErrorHandleResult::FAILED)
            {
                httpClient.end();
                return timetable;
            }

            String prettyTimeTable;

            serializeJsonPretty(responseJson, prettyTimeTable);
            Serial.println(prettyTimeTable);
        }
        else
        {
            Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
        }
    }

    httpClient.end();
    return timetable;
}

void CacheSubjects()
{
    if (!IsUserAuthenticated())
        return;

    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.printf("Failed to connect to untis");
        return;
    }

    httpClient.addHeader("Cookie", "JSESSIONID=" + sessionID);
    httpClient.addHeader("Content-Type", "application/json");

    JsonDocument requestBody;
    String requestString;

    requestBody["id"] = "2";
    requestBody["method"] = "getSubjects";
    requestBody["jsonrpc"] = "2.0";

    serializeJson(requestBody, requestString);

    int httpResponseCode = httpClient.POST(requestString);

    if (httpResponseCode > 0)
    {
        String responseString;
        JsonDocument responseJson;

        responseString = httpClient.getString();
        deserializeJson(responseJson, responseString);

        AuthenticationErrorHandleResult result = HandleAuthenticationError(responseJson);

        if (result == AuthenticationErrorHandleResult::SUCCESSFULLY_HANDLED)
        {
            CacheSubjects();
            return;
        }
        else if (result == AuthenticationErrorHandleResult::FAILED)
        {
            httpClient.end();
            return;
        }

        serializeJsonPretty(responseJson, responseString);

        Serial.printf("Is Result Array: %d\n", responseJson["result"].is<JsonArray>());
        Serial.printf("Is Result JsonObject: %d\n", responseJson["result"].is<JsonObject>());
        Serial.printf("Is element JsonObject: %d\n", responseJson["result"][0].is<JsonObject>());

        for (JsonObject subject : responseJson["result"].as<JsonArray>())
        {
            int subjectID = subject["id"];
            std::string subjectName = subject["name"];

            subjectIDToName[subjectID] = subjectName;
            Serial.printf("Stored ID %d as subject: %s\n", subjectID, subjectName.c_str());
        }

        Serial.println("Cached all subjects");
    }
    else
    {
        Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
    }

    httpClient.end();
}

void CacheRooms()
{
    if (!IsUserAuthenticated())
        return;

    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.printf("Failed to connect to untis");
        return;
    }

    httpClient.addHeader("Cookie", "JSESSIONID=" + sessionID);
    httpClient.addHeader("Content-Type", "application/json");

    JsonDocument requestBody;
    String requestString;

    requestBody["id"] = "2";
    requestBody["method"] = "getRooms";
    requestBody["jsonrpc"] = "2.0";

    serializeJson(requestBody, requestString);

    int httpResponseCode = httpClient.POST(requestString);

    if (httpResponseCode > 0)
    {
        String responseString;
        JsonDocument responseJson;

        responseString = httpClient.getString();
        deserializeJson(responseJson, responseString);

        AuthenticationErrorHandleResult result = HandleAuthenticationError(responseJson);

        if (result == AuthenticationErrorHandleResult::SUCCESSFULLY_HANDLED)
        {
            CacheRooms();
            return;
        }
        else if (result == AuthenticationErrorHandleResult::FAILED)
        {
            httpClient.end();
            return;
        }

        for (JsonObject room : responseJson["result"].as<JsonArray>())
        {
            int roomID = room["id"];
            std::string roomName = room["name"];

            roomIDToName[roomID] = roomName;
            Serial.printf("Stored ID %d as room: %s\n", roomID, roomName.c_str());
        }

        Serial.println("Cached all rooms");
    }
    else
    {
        Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
    }

    httpClient.end();
}

void CacheClasses()
{
    if (!IsUserAuthenticated())
        return;

    if (!httpClient.begin(client, jsonRPCURL))
    {
        Serial.printf("Failed to connect to untis");
        return;
    }

    httpClient.addHeader("Cookie", "JSESSIONID=" + sessionID);
    httpClient.addHeader("Content-Type", "application/json");

    JsonDocument requestBody;
    String requestString;

    requestBody["id"] = "2";
    requestBody["method"] = "getKlassen";
    requestBody["jsonrpc"] = "2.0";

    serializeJson(requestBody, requestString);

    int httpResponseCode = httpClient.POST(requestString);

    if (httpResponseCode > 0)
    {
        String responseString;
        JsonDocument responseJson;

        responseString = httpClient.getString();
        deserializeJson(responseJson, responseString);

        AuthenticationErrorHandleResult result = HandleAuthenticationError(responseJson);

        if (result == AuthenticationErrorHandleResult::SUCCESSFULLY_HANDLED)
        {
            CacheClasses();
            return;
        }
        else if (result == AuthenticationErrorHandleResult::FAILED)
        {
            httpClient.end();
            return;
        }

        for (JsonObject classData : responseJson["result"].as<JsonArray>())
        {
            int classID = classData["id"];
            std::string className = classData["name"];

            classIDToName[classID] = className;
            Serial.printf("Stored ID %d as class: %s\n", classID, className.c_str());
        }

        Serial.println("Cached all classes");
    }
    else
    {
        Serial.printf("Failed to send http response: %s\n", httpClient.errorToString(httpResponseCode).c_str());
    }

    httpClient.end();
}

bool IsUserAuthenticated()
{
    if (!authenticatedUser)
    {
        Serial.println("User not authenticated");
    }

    return authenticatedUser;
}

// void CheckForLimitError(JsonDocument jsonToCheck) only if actually needed (not sure if jsonrpc has rate limit)
// {

// }