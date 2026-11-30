#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiAP.h>

/*O que meu código faz é basicamente criar um acess point com o esp,
fazendo com que o celular possa se conectar com o microcontrolador e enviar as imagens */
const char* ssid = "Vmemory-Wifi";
const char* senha = "12345678";

WiFiServer server(80);
void setup() {
  Serial.begin(115200);

  WiFi.softAP(ssid, senha);

  if(!WiFi.softAP(ssid, senha)){
    log_e("Erro ao criar Access point");
  }
  IPAddress IP = WiFi.softAPIP();
  Serial.print("O IP da rede é: ");
  Serial.println(IP);
  server.begin();

  Serial.println("Servidor ligado");

}

void loop() {
  WiFiClient client = server.available();

  if(client) {
    Serial.println("Conectado.");
    //aqui é a parte padrão de requisições HTTP para o Ap, disponível na documentação.
    String currentline = " ";
    while (client.connected()){
      if(client.available()){
        char c = client.read();
        Serial.write(c);
        if (c == '\n'){
          if (currentline.length() == 0){
            client.println("HTTP/1.1 200 OK"); //HTTP status code 200, funcionando certinho
            client.println("Context-type: text/html");
            client.println();

            //Exibir na conexão http:
            client.println("<html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"></head>");
            client.println("<body><h1>VeMemory</h1></body></html>");

            client.println();

            break;            
          }else {
            currentline = "";
          }
        } else if (c != '\r') {
           currentline += c;
        }
      }
    }
    //fechar a conexão
    client.stop();
    Serial.println("Client desconectado.");
    Serial.println("");
  }
}

void Upload_foto(){

}
