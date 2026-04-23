#include <WiFiNINA.h>
#include <ArduinoJson.h>
#include <Arduino_JSON.h>
#include <aWOT.h>
#include <ArduinoHttpClient.h>
#include "wiring_private.h"
#include <ArduinoMqttClient.h>


//#define WIFI_SSID "Red-Operaciones"
//#define WIFI_PASSWORD "P3g4dur0"
  
#define WIFI_SSID "Red-Operaciones"
#define WIFI_PASSWORD "P3g4dur0"

WiFiServer server(80);
Application app;
IPAddress ip(192,168,0,201);
IPAddress subnet(255,255,255,0);

JSONVar myObject;
DynamicJsonDocument doc(2048);
String jsonData;

Uart mySerial (&sercom3, 1, 0, SERCOM_RX_PAD_1, UART_TX_PAD_0);

String color,auxColor;
String orden,auxOrden;
String titulo;
String fecha;
String versionEtiqueta;

int impresora = 2;
const unsigned int MAX_MESSAGE_LENGTH = 100;
char bufferDatosImpresora1[1000];
char bufferPesoImpresora1[1000];
char bufferMensajeImpresora2[1000];
char bufProducto[MAX_MESSAGE_LENGTH];
char bufFecha[MAX_MESSAGE_LENGTH];
char bufLote[MAX_MESSAGE_LENGTH];
char bufPeso[MAX_MESSAGE_LENGTH];
char mensaje[MAX_MESSAGE_LENGTH];
char weight[MAX_MESSAGE_LENGTH];
char bufTitulo[MAX_MESSAGE_LENGTH];
char bufVersion[MAX_MESSAGE_LENGTH];

void index(Request &req, Response &res) {
  res.print("Hello World!");
}

void response(String key,Response &res){
  if (key==""){
    res.set("Content-Type", "application/json");
    res.print("{\"status\": \"error\"}");
    res.status(400);
  }
}

void imprimir(Request &req, Response &res) {
  deserializeJson(doc, req);
  //-----------------------------------------------------ALMACENA BUFFER FECHA----------------------------------------------------//
  String date = doc["Fecha"];
  //se almacena la fecha configurada, para su posterior impresion
  if (date != "null"){
    fecha=date;
  }
  response(date,res);
  int lenFecha=fecha.length() +1;
  //char bufPeso[lenPeso];
  fecha.toCharArray(bufFecha,lenFecha);
  //-------------------------------------------------ALMACENA BUFFER PRODUCTO----------------------------------------------------//
  String producto = doc["Color"];
  //se almacena el producto configurado, para su posterior impresion
  if (producto != "null"){
    color=producto;
  }
  response(producto,res);
  
  int lenProducto=color.length() +1;
  //Gestiona el titulo de la etiqueta acorde al producto seleccionado
  if(color=="Cemento"){
    titulo="CEMENTO";
  }else{
    titulo="BOLSITA DE COLOR";
  }
 
  titulo.toCharArray(bufTitulo,100);
  color.toCharArray(bufProducto,lenProducto);
  //----------------------------------------------------ALMACENA BUFFER LOTE-----------------------------------------------------//
  String lote = doc["Lote"];
  // se almacena el lote configurado, para su posterior impresion
  if (lote != "null"){
    orden=lote;
  }
  response(lote,res);
  int lenLote=orden.length() +1;
  orden.toCharArray(bufLote,lenLote);
  //-----------------------------------------------------ALMACENA BUFFER PESO----------------------------------------------------//
  String peso = doc["peso"];
  response(peso,res);
  int lenPeso=peso.length() +1;
  peso.toCharArray(bufPeso,lenPeso);
  String imprimir = doc["imprimir"];
  response(imprimir,res);
  //-----------------------------------------------------ALMACENA BUFFER VERSION----------------------------------------------------//
  String version = doc["Version"];
  // se almacena el lote configurado, para su posterior impresion
  if (version != "null"){
    versionEtiqueta=version;
  }
  response(version,res);
  int lenVersion=versionEtiqueta.length() +1;
  versionEtiqueta.toCharArray(bufVersion,lenVersion);
  // ---------------------------------------------------JUNTAR MENSAJE PARA IMPRIMIR---------------------------------------------//
  sprintf(bufferDatosImpresora1,"*\r\n%s\r\n%s\r\n",bufProducto,bufLote);
  sprintf(bufferPesoImpresora1,"%s\r\n",bufPeso);
  
  serializeJson(doc, Serial);
  Serial.println("");
  //-------------------------------------IMPRIMIR SOLO EL PESO O IMPRIMIR NUEVA CONFIGURACION------------------------------------//
  if (impresora==1){
    if (imprimir =="True"){
      Serial.println(bufferPesoImpresora1);
      Serial1.print(bufferPesoImpresora1);
    }else{
      Serial.println(bufferDatosImpresora1);
      Serial1.print(bufferDatosImpresora1);
    }
  }else{
    if (imprimir =="True"){//si llega el peso desde el configurador, imprime la secuencia completa del formato de la etiqueta
      //---------------------------------Secuencia de mensaje para el formato de impresión----------------------------------------//
      //"CLS\rTEXT 40,30,\"2\",0,1,1,\"%s\"\rTEXT 280,30,\"1\",0,1,1,FORMAT$(NOW,\"dd/mm/yy hh:nn AM/PM\")\rBAR 20,60,420,3\rTEXT 40,75,\"D.FNT\",0,1,1,\"PRODUCTO:\"\r
      //TEXT 280,75,\"2\",0,1,1,\"%s\"\rTEXT 40,105,\"D.FNT\",0,1,1,\"CONSECUTIVO:\"\rTEXT 280,105,\"2\",0,1,1,@LABEL\rTEXT 40,135,\"D.FNT\",0,1,1,\"LOTE:\"\r
      //TEXT 280,135,\"2\",0,1,1,\"%s\"\rTEXT 40,185,\"2\",0,1,1,\"PESO (KG):\"\rTEXT 40,235,\"5.EFT\",0,1,1,\"%s\"\rPUTBMP 740,165, \"Logo.bmp\",1,60\rPRINT 1\rEND\r\n",bufTitulo,bufProducto,bufLote,bufPeso
      
      sprintf(bufferMensajeImpresora2,"CLS\rTEXT 20,10,\"2\",0,1,1,\"%s\"\rTEXT 260,15,\"1\",0,1,1,\"%s\"\rBAR 10,30,445,3\rTEXT 20,60,\"D.FNT\",0,1,1,\"PRODUCTO:\"\rTEXT 260,60,\"2\",0,1,1,\"%s\"\rTEXT 20,90,\"D.FNT\",0,1,1,\"CONSECUTIVO:\"\rTEXT 260,90,\"2\",0,1,1,@LABEL\rTEXT 20,120,\"D.FNT\",0,1,1,\"LOTE:\"\rTEXT 260,120,\"2\",0,1,1,\"%s\"\rTEXT 20,170,\"2\",0,1,1,\"PESO (KG):\"\rTEXT 30,220,\"5.EFT\",0,1,1,\"%s\"\rPUTBMP 760,150, \"lgs.bmp\",1,80\rTEXT 860, 275,\"A.FNT\",0,1,1,1,\"REG-066\"\rTEXT 860, 290,\"A.FNT\",0,1,1,1,\"%s\"\rPRINT 1\rEND\r\n",bufTitulo,bufFecha,bufProducto,bufLote,bufPeso,bufVersion);
      Serial.println(bufferMensajeImpresora2);
      Serial1.print(bufferMensajeImpresora2);
    }
    if(color != auxColor || orden != auxOrden){// si llega el producto o el lote, solo envía las configuraciones de los margenes de la etiqueta y resetea el contador de etiquetas
      sprintf(bufferMensajeImpresora2,"SIZE 2.29,1.61\rGAP 0\rDIRECTION 1,0\rREFERENCE 0,0\rOFFSET 0\rSET PEEL ON\rSET CUTTER 1\r@LABEL=1\r\n");
      Serial.println(bufferMensajeImpresora2);
      Serial.println(bufFecha);
      Serial1.print(bufferMensajeImpresora2);
      auxColor=color;
      auxOrden=orden;
    }
  }

  res.set("Content-Type", "application/json");
  res.println("{\"status\": \"ok\"}");
  
  return res.status(201);
}


// Se establece la conexión con el cliente
void cliente() {
  WiFiClient client = server.available();
  if (client.connected()){
    app.process(&client);
    client.stop();
  }
}
// Se establece la conexión con la red wifi
void conectar() {
    delay(500);
    WiFiDrv::analogWrite(25, 100);
    WiFiDrv::analogWrite(26, 0);
    WiFiDrv::analogWrite(27, 0);
    Serial.print(".");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}
  
void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);
  mySerial.begin(9600);

  pinPeripheral(1, PIO_SERCOM); //Assign RX function to pin 1
  pinPeripheral(0, PIO_SERCOM); //Assign TX function to pin 0

  WiFiDrv::pinMode(25, OUTPUT); //define green pin
  WiFiDrv::pinMode(26, OUTPUT); //define red pin
  WiFiDrv::pinMode(27, OUTPUT); //define blue pin
  app.get("/", &index);
  app.post("/", &imprimir);
  server.begin();
}
  
void loop() { 
  if (WiFi.status() == WL_CONNECTED) {
    WiFiDrv::analogWrite(25, 0);
    WiFiDrv::analogWrite(26, 0);
    WiFiDrv::analogWrite(27, 100);
   // Serial.print(WiFi.status());
    cliente();
  }else{
    WiFiDrv::analogWrite(25, 0);
    WiFiDrv::analogWrite(26, 100);
    WiFiDrv::analogWrite(27, 0);
    conectar();
  }
  while (mySerial.available()) {
    static unsigned int posMensaje = 0;
    char arrCharByte = mySerial.read();
    // gestionar si hay llegado mensaje por el serial
    if ( arrCharByte != '\n' && (posMensaje < MAX_MESSAGE_LENGTH - 1) ){
      //en cada ciclo, acumula caracter por caracter hasta terminal el mensaje
      mensaje[posMensaje] = arrCharByte;
      posMensaje++;
    }else{
      // si ya se acumuló todo el mensaje, se guarda en un json, y se imprime el mensaje recibido
      mensaje[posMensaje] = '\0';
      //imprime el mensaje recibido
      Serial.print("Mensaje Recibido: ");
      Serial.println(mensaje);
      Serial.println();
      // se resetea la variable donde se guarda el mensaje para acumular otro nuevo
      posMensaje = 0;
      if (impresora==1){
        Serial1.print(mensaje);
      }else{
        sscanf(mensaje,"Weight: %s",weight);
        Serial.println(weight);
        sprintf(bufferMensajeImpresora2,"CLS\rTEXT 20,10,\"2\",0,1,1,\"%s\"\rTEXT 260,15,\"1\",0,1,1,\"%s\"\rBAR 10,30,445,3\rTEXT 20,60,\"D.FNT\",0,1,1,\"PRODUCTO:\"\rTEXT 260,60,\"2\",0,1,1,\"%s\"\rTEXT 20,90,\"D.FNT\",0,1,1,\"CONSECUTIVO:\"\rTEXT 260,90,\"2\",0,1,1,@LABEL\rTEXT 20,120,\"D.FNT\",0,1,1,\"LOTE:\"\rTEXT 260,120,\"2\",0,1,1,\"%s\"\rTEXT 20,170,\"2\",0,1,1,\"PESO (KG):\"\rTEXT 30,220,\"5.EFT\",0,1,1,\"%s\"\rPUTBMP 760,150, \"lgs.bmp\",1,80\rTEXT 860, 275,\"A.FNT\",0,1,1,1,\"REG-066\"\rTEXT 860, 290,\"A.FNT\",0,1,1,1,\"%s\"\rPRINT 1\rEND\r\n",bufTitulo,bufFecha,bufProducto,bufLote,weight,bufVersion);
        Serial1.print(bufferMensajeImpresora2);
        Serial.println(bufferMensajeImpresora2);
      }
    }
  } 
}

// Attach the interrupt handler to the SERCOM
void SERCOM3_Handler(){
  mySerial.IrqHandler();
}