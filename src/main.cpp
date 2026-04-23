#include <WiFiNINA.h>
#include <ArduinoJson.h>
#include <aWOT.h>
#include "wiring_private.h"

// ---------------- WIFI ----------------
#define WIFI_SSID "Red-Operaciones"
#define WIFI_PASSWORD "P3g4dur0"

// ---------------- CONFIG ----------------
#define MAX_STR 100
#define BUFFER_SIZE 512

WiFiServer server(80);
Application app;

// ---------------- SERIAL ----------------
Uart mySerial(&sercom3, 1, 0, SERCOM_RX_PAD_1, UART_TX_PAD_0);

// ---------------- ESTRUCTURA ----------------
struct Etiqueta {
  char producto[MAX_STR];
  char lote[MAX_STR];
  char fecha[MAX_STR];
  char version[MAX_STR];
  char titulo[MAX_STR];
};

Etiqueta etiqueta;

// ---------------- BUFFERS ----------------
char bufferPrint[BUFFER_SIZE];
char mensaje[MAX_STR];
char weight[MAX_STR];

int impresora = 2;

// ---------------- FUNCIONES ----------------

void setTitulo() {
  if (strcmp(etiqueta.producto, "Cemento") == 0) {
    strcpy(etiqueta.titulo, "CEMENTO");
  } else {
    strcpy(etiqueta.titulo, "BOLSITA DE COLOR");
  }
}

bool parseJSON(Request &req, DynamicJsonDocument &doc, Response &res) {
  DeserializationError error = deserializeJson(doc, req);
  if (error) {
    res.status(400);
    res.print("{\"error\":\"Invalid JSON\"}");
    return false;
  }
  return true;
}

void copiarCampo(const JsonVariant &var, char *dest, size_t size) {
  if (!var.isNull()) {
    strncpy(dest, var.as<const char*>(), size);
    dest[size - 1] = '\0';
  }
}

void generarEtiqueta(char *peso) {
  snprintf(bufferPrint, BUFFER_SIZE,
    "CLS\r"
    "TEXT 20,10,\"2\",0,1,1,\"%s\"\r"
    "TEXT 260,15,\"1\",0,1,1,\"%s\"\r"
    "BAR 10,30,445,3\r"
    "TEXT 20,60,\"D.FNT\",0,1,1,\"PRODUCTO:\"\r"
    "TEXT 260,60,\"2\",0,1,1,\"%s\"\r"
    "TEXT 20,90,\"D.FNT\",0,1,1,\"CONSECUTIVO:\"\r"
    "TEXT 260,90,\"2\",0,1,1,@LABEL\r"
    "TEXT 20,120,\"D.FNT\",0,1,1,\"LOTE:\"\r"
    "TEXT 260,120,\"2\",0,1,1,\"%s\"\r"
    "TEXT 20,170,\"2\",0,1,1,\"PESO (KG):\"\r"
    "TEXT 30,220,\"5.EFT\",0,1,1,\"%s\"\r"
    "PUTBMP 760,150, \"lgs.bmp\",1,80\r"
    "TEXT 860,275,\"A.FNT\",0,1,1,1,\"REG-066\"\r"
    "TEXT 860,290,\"A.FNT\",0,1,1,1,\"%s\"\r"
    "PRINT 1\rEND\r\n",
    etiqueta.titulo,
    etiqueta.fecha,
    etiqueta.producto,
    etiqueta.lote,
    peso,
    etiqueta.version
  );
}

void configurarImpresora() {
  snprintf(bufferPrint, BUFFER_SIZE,
    "SIZE 2.29,1.61\r"
    "GAP 0\r"
    "DIRECTION 1,0\r"
    "REFERENCE 0,0\r"
    "OFFSET 0\r"
    "SET PEEL ON\r"
    "SET CUTTER 1\r"
    "@LABEL=1\r\n"
  );

  Serial1.print(bufferPrint);
}

// ---------------- ENDPOINT ----------------

void imprimir(Request &req, Response &res) {
  DynamicJsonDocument doc(512);

  if (!parseJSON(req, doc, res)) return;

  copiarCampo(doc["Color"], etiqueta.producto, MAX_STR);
  copiarCampo(doc["Lote"], etiqueta.lote, MAX_STR);
  copiarCampo(doc["Fecha"], etiqueta.fecha, MAX_STR);
  copiarCampo(doc["Version"], etiqueta.version, MAX_STR);

  setTitulo();

  const char* peso = doc["peso"] | "";
  const char* imprimirFlag = doc["imprimir"] | "False";

  if (strcmp(imprimirFlag, "True") == 0) {
    generarEtiqueta((char*)peso);
    Serial1.print(bufferPrint);
  } else {
    configurarImpresora();
  }

  res.set("Content-Type", "application/json");
  res.status(200);
  res.print("{\"status\":\"ok\"}");
}

// ---------------- WEB ----------------

void index(Request &req, Response &res) {
  res.print("OK");
}

void cliente() {
  WiFiClient client = server.available();
  if (client) {
    app.process(&client);
    client.stop();
  }
}

void conectar() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);
  mySerial.begin(9600);

  pinPeripheral(1, PIO_SERCOM);
  pinPeripheral(0, PIO_SERCOM);

  app.get("/", &index);
  app.post("/", &imprimir);

  server.begin();
}

// ---------------- LOOP ----------------

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiDrv::analogWrite(25, 0);
    WiFiDrv::analogWrite(26, 0);
    WiFiDrv::analogWrite(27, 100);
    cliente();
  } else {
    WiFiDrv::analogWrite(25, 0);
    WiFiDrv::analogWrite(26, 100);
    WiFiDrv::analogWrite(27, 0);
    conectar();
  }

  while (mySerial.available()) {
    static uint8_t pos = 0;
    char c = mySerial.read();

    if (c != '\n' && pos < MAX_STR - 1) {
      mensaje[pos++] = c;
    } else {
      mensaje[pos] = '\0';
      pos = 0;

      Serial.print("RX: ");
      Serial.println(mensaje);

      if (impresora == 2) {
        sscanf(mensaje, "Weight: %99s", weight);
        generarEtiqueta(weight);
        Serial1.print(bufferPrint);
      } else {
        Serial1.print(mensaje);
      }
    }
  }
}

// ---------------- INTERRUPT ----------------

void SERCOM3_Handler() {
  mySerial.IrqHandler();
}