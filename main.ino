/*Código principal, dependendo da IDE ele vai ficar como se tivesse errado (linhas vermelhas), mas não é um problema,
pois nós vamos usar outra IDE na hora de fazer o upload do código pro esp32.*/

//IMPORTANTÍSSIMO: precisamos ter ciência do que estamos fazendo, pois vamos explicar o código e nossas decisões na apresentação.
#include <Wifi.h>
#include <WiFiClient.h>
#include <WiFiAP.h>

/*O que meu código faz é basicamente criar um acess point com o esp,
fazendo com que o celular possa se conectar com o microcontrolador e enviar as imagens */

//senha e nome do AP
const char* ssid = "Vmemory-Wifi";
const char* senha = "12345678";

Wifiserver server(80);
void setup() {
  Serial.begin(115200);

  Wifi.softAP(ssid, senha);

  if(!Wifi.softAP(ssid, senha)){
    log_e("Erro ao criar Access point");
  }
  IPAddress IP = Wifi.softAPIP();
  Serial.print("O IP da rede é: ");
  Serial.println(IP);
  server.begin();

  Serial.println("Servidor ligado");
}

void loop() {
  Wificlient client = server.avaliable()

  if(client) {
    Serial.println("Conectado.");
    //aqui é a parte padrão de requisições HTTP para o Ap, disponível na documentação.
    String currentline = " ";
    while (client.connected()){
      if(client.avaliable()){
        char c = client.read();
        Serial.write(c);
        if (c == '\n'){
          if (currentLine.length() == 0){
            client.println("HTTP/1.1 200 OK"); //HTTP status code 200, funcionando certinho
            client.println("Context-type: text/html");
            client.prinln();

            //Exibir na conexão http:
            client.println("<html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"></head>");
            client.println("<body><h1>VeMemory</h1></body></html>");

            client.println();

            break;            
          }else {
            currentLine = "";
          }
        } else if (c != '\r') {
           currentLine += c;
        }
      }
    }
    //fechar a conexão
    client.stop();
    Serial.prinln("Client desconectado.");
    Serial.println("");
  }
}
