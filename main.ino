#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>
#include <SPI.h>

/*Meu código basicamente cria um AP pro esp32 e faz o upload pro cartão SD*/

const int pinoCS = 10;
const char* ssid = "Vmemory-Wifi";
const char* senha = "12345678";

WebServer server(80);

//Essa página de HTML é bem básico, peguei inspiração de um tutorial do amigo russo
const char page[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>VeMemory Web Server</title>
  <style>
    body { background-color: #305a36; font-family: Arial; color: #000000; }
  </style>
</head>
<body>
  <div style="text-align: center; background-color: rgb(189, 253, 253); padding: 20px; margin: 10%; border-radius: 25px;">
    <form method="post" action="/upload" enctype="multipart/form-data">
      <input style="text-align: center;" type="file" name="upload" accept="image/*">
      <br><br>
      <input type="submit" value="Upload">
    </form>
  </div>
</body>
</html>
)rawliteral";

void RootResponse() {
  server.send(200, "text/html", page);
}

void NotFound() {
  String response = "File not found\n";
  response += "URI: " + server.uri() + "\nMethod: ";
  response += (server.method() == HTTP_GET) ? "GET" : "POST";
  response += "\n";
  server.send(404, "text/plain", response);
}

void UploadOK() {
  server.send(200, "text/html",
    "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'></head>"
    "<body style='font-family:Arial;text-align:center'><h2>Arquivo enviado!</h2>"
    "<a href='/'>Enviar outro</a></body></html>");
}
//aqui tá como upload foto mas recebe qualquer arquivo
void Upload_foto() {
  HTTPUpload& upload = server.upload();
  static File uploadFile;

  if(upload.status == UPLOAD_FILE_START) {
    String filename = upload.filename;
    if (!filename.startsWith("/")) {
      filename = "/" + filename;
    }

    Serial.print("Começando o upload de: ");
    Serial.println(filename);

    if (SD.exists(filename)) {
      SD.remove(filename);
    }

    uploadFile = SD.open(filename, FILE_WRITE);
    if (!uploadFile) {
      Serial.println("Erro ao abrir arquivo no cartão SD");
    }
  }
  else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      uploadFile.write(upload.buf, upload.currentSize);
    }
  }
  else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
      Serial.println("Arquivo recebido!");
    }
  }
}

void setup() {
  Serial.begin(115200);

  if (!SD.begin(pinoCS)) {
    Serial.println("Erro ao inicializar o cartão SD");
  } else {
    Serial.println("Cartão inicializado com sucesso");
  }

  if (!WiFi.softAP(ssid, senha)) {
    Serial.println("Erro ao criar Access Point");
  }

  IPAddress IP = WiFi.softAPIP();
  Serial.print("O IP da rede é: ");
  Serial.println(IP);

  server.on("/", HTTP_GET, RootResponse);
  server.on("/upload", HTTP_POST, UploadOK, Upload_foto);
  server.onNotFound(NotFound);
  server.begin();

  Serial.println("Servidor ligado");
}

void loop() {
  server.handleClient();
}