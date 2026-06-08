#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid = "";
const char* password = "";
const char* apiKey = "sk-proj-";
const char* html = R"(
<!DOCTYPE html>
<html lang="uk">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Home</title>
    <style>
        :root {
            --bg-color: #f4f7f6;
            --card-bg: #ffffff;
            --text-color: #333333;
            --primary-color: #007bff;
            --primary-hover: #0056b3;
            --border-color: #e0e0e0;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background-color: var(--bg-color);
            color: var(--text-color);
            margin: 0;
            padding: 20px;
            display: flex;
            flex-direction: column;
            align-items: center;
            justify-content: center;
            min-height: 100vh;
            box-sizing: border-box;
        }

        .container {
            width: 100%;
            max-width: 600px;
            background: var(--card-bg);
            padding: 30px;
            border-radius: 16px;
            box-shadow: 0 10px 25px rgba(0, 0, 0, 0.05);
        }

        h2 {
            margin-top: 0;
            margin-bottom: 20px;
            font-size: 24px;
            text-align: center;
            color: #222;
        }

        .search-form {
            display: flex;
            gap: 10px;
            margin-bottom: 25px;
        }

        .input-field {
            flex: 1;
            padding: 12px 16px;
            border: 2px solid var(--border-color);
            border-radius: 8px;
            font-size: 16px;
            outline: none;
            transition: border-color 0.3s, box-shadow 0.3s;
        }

        .input-field:focus {
            border-color: var(--primary-color);
            box-shadow: 0 0 0 3px rgba(0, 123, 255, 0.15);
        }

        .submit-btn {
            padding: 12px 24px;
            background-color: var(--primary-color);
            color: white;
            border: none;
            border-radius: 8px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            transition: background-color 0.2s, transform 0.1s;
        }

        .submit-btn:hover {
            background-color: var(--primary-hover);
        }

        .submit-btn:active {
            transform: scale(0.98);
        }

        #dialog {
            padding: 15px;
            border-radius: 8px;
            background-color: #f9f9f9;
            border-left: 4px solid var(--primary-color);
            font-size: 16px;
            line-height: 1.5;
            min-height: 50px;
            display: none; /* ховаємо блок, поки він порожній */
        }

        #dialog.active {
            display: block;
            animation: fadeIn 0.3s ease-in-out;
        }

        @keyframes fadeIn {
            from { opacity: 0; transform: translateY(5px); }
            to { opacity: 1; transform: translateY(0); }
        }
    </style>
</head>
<body>

    <div class="container">
        <h2>Запитай що завгодно</h2>

        <form action="/" name="ask" class="search-form">
            <input type="text" placeholder="Введіть ваше запитання..." id="prompt" class="input-field" required>
            <button type="submit" class="submit-btn">Запитати</button>
        </form>

        <div id="dialog"></div>
    </div>

    <script>
        document.forms.ask.onsubmit = e => {
            e.preventDefault();

            const prompt = document.getElementById('prompt').value;
            const dialog = document.getElementById('dialog');

            // Очищення та підготовка вікна відповіді
            dialog.classList.remove('active');
            dialog.innerHTML = '<i>Завантаження...</i>';
            dialog.classList.add('active');

            fetch('/ask?prompt=' + encodeURIComponent(prompt)) // encodeURIComponent додано для безпеки спецсимволів у URL
            .then(res => res.text())
            .then(data => {
                dialog.innerHTML = data;
            })
            .catch(err => {
                dialog.innerHTML = '<span style="color: red;">Помилка завантаження даних.</span>';
            });
        }
    </script>
</body>
</html>
)";

WebServer server(8089);

String askChatGpt(String prompt) {
    HTTPClient http;
    http.begin("https://api.openai.com/v1/chat/completions");
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + apiKey);

    JsonDocument doc;
    doc["model"] = "gpt-3.5-turbo";
    doc["messages"][0]["role"] = "user";
    doc["messages"][0]["content"] = prompt;

    String requestBody;
    serializeJson(doc, requestBody);

    int httpCode = http.POST(requestBody);
    String response = "";

    if (httpCode == 200) {
        String raw = http.getString();

        JsonDocument responseDoc;
        deserializeJson(responseDoc, raw);
        response = responseDoc["choices"][0]["message"]["content"].as<String>();
    } else {
        response = "ERROR: " + String(httpCode);
    }

    return response;
}

void home() {
    server.send(200, "text/html", html);
}

void ask() {
    String prompt = server.arg("prompt");
    String response = askChatGpt(prompt);

    Serial.println(response);
    server.send(200, "text/plain", response);
}

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
    }

    Serial.println(" ");
    Serial.println(WiFi.localIP());

    server.on("/", home);
    server.on("/ask", ask);
    server.begin();
}

void loop() {
    server.handleClient();
}
