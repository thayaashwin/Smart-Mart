#include <WiFi.h>
#include <WebServer.h>
#include <U8g2lib.h>

// ---------------- WIFI ----------------

const char* ssid = "wifi name";
const char* password = "your wifi pass";

WebServer server(80);

// ---------------- OLED ----------------

U8G2_SSD1306_128X64_NONAME_F_4W_SW_SPI oled(
  U8G2_R0, 18, 19, 4, 22, 21
);

// ---------------- PINS ----------------

#define UP 25
#define DOWN 26
#define BACK 27
#define REMOVE 14
#define SELECT 13
#define HOME 32
#define BUZZER 23

// ---------------- PRODUCTS ----------------

struct Product {
  String name;
  int price;
  String location;
};

Product products[] = {
  {"Milk", 30, "Dairy A1"},
  {"Bread", 40, "Bakery B2"},
  {"Biscuits", 20, "Snacks C1"},
  {"Juice", 50, "Drinks D3"}
};

const int productCount = 4;

// ---------------- CART ----------------

int quantity[4] = {0, 0, 0, 0};

int selectedProduct = 0;
int cartIndex = 0;
int menuIndex = 0;

int total = 0;
int totalItems = 0;

String lastAction = "Trolley Ready";
String checkoutStatus = "Not Started";

// ---------------- SCREENS ----------------

enum Screen {
  HOME_SCREEN,
  PRODUCT_SCREEN,
  CART_SCREEN,
  CHECKOUT_SCREEN
};

Screen currentScreen = HOME_SCREEN;

// ---------------- BUTTON CONTROL ----------------

bool buttonPressed(int pin) {
  static unsigned long lastPress[40] = {0};

  if (digitalRead(pin) == LOW) {
    if (millis() - lastPress[pin] > 220) {
      lastPress[pin] = millis();
      return true;
    }
  }

  return false;
}

// ---------------- CALCULATE BILL ----------------

void calculateTotal() {
  total = 0;
  totalItems = 0;

  for (int i = 0; i < productCount; i++) {
    total += quantity[i] * products[i].price;
    totalItems += quantity[i];
  }
}

// ---------------- BUZZER ----------------

void beep() {
  tone(BUZZER, 2000, 100);
}

// ---------------- OLED DISPLAY ----------------

void showOLED() {

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);

  if (currentScreen == HOME_SCREEN) {

    oled.setFont(u8g2_font_7x14B_tf);
    oled.drawStr(20, 13, "SMART MART");

    oled.setFont(u8g2_font_6x10_tf);

    String options[] = {
      "Browse Products",
      "View Cart",
      "Checkout"
    };

    for (int i = 0; i < 3; i++) {
      if (menuIndex == i) {
        oled.drawStr(5, 29 + i * 12, ">");
      }

      oled.drawStr(17, 29 + i * 12, options[i].c_str());
    }

    oled.drawHLine(0, 64, 128);

  }

  else if (currentScreen == PRODUCT_SCREEN) {

    oled.drawStr(0, 10, "PRODUCT SELECTION");

    oled.drawHLine(0, 13, 128);

    oled.setFont(u8g2_font_7x14B_tf);
    oled.drawStr(0, 30, products[selectedProduct].name.c_str());

    oled.setFont(u8g2_font_6x10_tf);

    String price = "Price: Rs." +
                   String(products[selectedProduct].price);

    String location = "Location: " +
                      products[selectedProduct].location;

    oled.drawStr(0, 43, price.c_str());
    oled.drawStr(0, 55, location.c_str());
    oled.drawStr(0, 64, "SELECT: ADD  BACK: HOME");

  }

  else if (currentScreen == CART_SCREEN) {

    calculateTotal();

    oled.drawStr(0, 10, "YOUR SHOPPING CART");

    oled.drawHLine(0, 13, 128);

    int found = -1;
    int count = 0;

    for (int i = 0; i < productCount; i++) {
      if (quantity[i] > 0) {
        if (count == cartIndex) {
          found = i;
          break;
        }
        count++;
      }
    }

    if (found == -1) {
      oled.drawStr(15, 34, "Cart is Empty");
    }

    else {

      oled.drawStr(0, 29, products[found].name.c_str());

      String qty = "Qty: " + String(quantity[found]);

      oled.drawStr(0, 42, qty.c_str());

      String price = "Price: Rs." +
                     String(quantity[found] *
                            products[found].price);

      oled.drawStr(0, 55, price.c_str());
    }

    String bill = "Total: Rs." + String(total);

    oled.drawStr(0, 64, bill.c_str());

  }

  else if (currentScreen == CHECKOUT_SCREEN) {

    oled.setFont(u8g2_font_7x14B_tf);
    oled.drawStr(15, 15, "CHECKOUT");

    oled.setFont(u8g2_font_6x10_tf);

    calculateTotal();

    String items = "Items: " + String(totalItems);
    String bill = "Total: Rs." + String(total);

    oled.drawStr(5, 30, items.c_str());
    oled.drawStr(5, 43, bill.c_str());

    oled.drawStr(5, 56, checkoutStatus.c_str());

  }

  oled.sendBuffer();
}

// ---------------- BUTTON FUNCTIONS ----------------

void handleButtons() {

  if (buttonPressed(HOME)) {
    currentScreen = HOME_SCREEN;
    menuIndex = 0;
    lastAction = "Home Screen";
    beep();
  }

  if (currentScreen == HOME_SCREEN) {

    if (buttonPressed(UP)) {
      menuIndex--;
      if (menuIndex < 0) menuIndex = 2;
      beep();
    }

    if (buttonPressed(DOWN)) {
      menuIndex++;
      if (menuIndex > 2) menuIndex = 0;
      beep();
    }

    if (buttonPressed(SELECT)) {

      beep();

      if (menuIndex == 0) {
        currentScreen = PRODUCT_SCREEN;
      }

      else if (menuIndex == 1) {
        currentScreen = CART_SCREEN;
        cartIndex = 0;
      }

      else if (menuIndex == 2) {
        currentScreen = CHECKOUT_SCREEN;
        checkoutStatus = "Not Started";
      }
    }
  }

  else if (currentScreen == PRODUCT_SCREEN) {

    if (buttonPressed(UP)) {
      selectedProduct--;
      if (selectedProduct < 0)
        selectedProduct = productCount - 1;

      beep();
    }

    if (buttonPressed(DOWN)) {
      selectedProduct++;
      if (selectedProduct >= productCount)
        selectedProduct = 0;

      beep();
    }

    if (buttonPressed(SELECT)) {

      quantity[selectedProduct]++;

      calculateTotal();

      lastAction = products[selectedProduct].name +
                   " Added";

      beep();
    }

    if (buttonPressed(BACK)) {
      currentScreen = HOME_SCREEN;
      beep();
    }
  }

  else if (currentScreen == CART_SCREEN) {

    if (buttonPressed(UP)) {
      cartIndex--;
      if (cartIndex < 0) cartIndex = 3;
      beep();
    }

    if (buttonPressed(DOWN)) {
      cartIndex++;
      if (cartIndex > 3) cartIndex = 0;
      beep();
    }

    if (buttonPressed(REMOVE)) {

      int count = 0;

      for (int i = 0; i < productCount; i++) {

        if (quantity[i] > 0) {

          if (count == cartIndex) {

            quantity[i]--;

            lastAction = products[i].name +
                         " Removed";

            break;
          }

          count++;
        }
      }

      calculateTotal();
      beep();
    }

    if (buttonPressed(BACK)) {
      currentScreen = HOME_SCREEN;
      beep();
    }
  }

  else if (currentScreen == CHECKOUT_SCREEN) {

    if (buttonPressed(SELECT)) {

      calculateTotal();

      if (totalItems == 0) {

        checkoutStatus = "Cart is Empty";
        lastAction = "Empty Cart";

      }

      else {

        checkoutStatus = "Payment Demo OK";
        lastAction = "Checkout Completed";

        for (int i = 0; i < productCount; i++) {
          quantity[i] = 0;
        }

        calculateTotal();
      }

      beep();
    }

    if (buttonPressed(BACK)) {
      currentScreen = HOME_SCREEN;
      beep();
    }
  }
}

// ---------------- JSON API ----------------

String jsonData() {

  calculateTotal();

  String json = "{";

  json += "\"screen\":\"" + String(
    currentScreen == HOME_SCREEN ? "Home" :
    currentScreen == PRODUCT_SCREEN ? "Products" :
    currentScreen == CART_SCREEN ? "Cart" :
    "Checkout"
  ) + "\",";

  json += "\"selectedProduct\":\"" +
          products[selectedProduct].name + "\",";

  json += "\"price\":" +
          String(products[selectedProduct].price) + ",";

  json += "\"location\":\"" +
          products[selectedProduct].location + "\",";

  json += "\"total\":" + String(total) + ",";

  json += "\"totalItems\":" + String(totalItems) + ",";

  json += "\"lastAction\":\"" + lastAction + "\",";

  json += "\"checkoutStatus\":\"" +
          checkoutStatus + "\",";

  json += "\"cart\":[";

  bool first = true;

  for (int i = 0; i < productCount; i++) {

    if (quantity[i] > 0) {

      if (!first) json += ",";

      json += "{";

      json += "\"name\":\"" + products[i].name + "\",";
      json += "\"price\":" + String(products[i].price) + ",";
      json += "\"quantity\":" + String(quantity[i]) + ",";
      json += "\"location\":\"" +
              products[i].location + "\",";
      json += "\"subtotal\":" +
              String(quantity[i] * products[i].price);

      json += "}";

      first = false;
    }
  }

  json += "]}";

  return json;
}

// ---------------- WEB DASHBOARD ----------------

void handleRoot() {

  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<title>SMART MART Trolley</title>

<meta name="viewport" content="width=device-width, initial-scale=1">

<style>

body {
  margin:0;
  font-family:Arial;
  background:#101827;
  color:white;
}

header {
  background:#172b4d;
  padding:20px;
  text-align:center;
  font-size:25px;
  font-weight:bold;
}

.container {
  padding:20px;
  max-width:1000px;
  margin:auto;
}

.cards {
  display:grid;
  grid-template-columns:repeat(auto-fit,minmax(180px,1fr));
  gap:15px;
}

.card {
  background:#1e293b;
  padding:20px;
  border-radius:12px;
}

.card h3 {
  color:#94a3b8;
}

.value {
  font-size:25px;
  color:#38bdf8;
}

table {
  width:100%;
  border-collapse:collapse;
  margin-top:15px;
}

th,td {
  padding:13px;
  border-bottom:1px solid #334155;
  text-align:left;
}

.status {
  background:#1e293b;
  padding:18px;
  margin-top:20px;
  border-radius:12px;
}

h2 {
  color:#38bdf8;
}

</style>
</head>

<body>

<header>SMART MART - SMART TROLLEY</header>

<div class="container">

<h2>Live Trolley Status</h2>

<div class="cards">

<div class="card">
<h3>Total Items</h3>
<div class="value" id="items">0</div>
</div>

<div class="card">
<h3>Total Bill</h3>
<div class="value" id="total">&#8377;0</div>
</div>

<div class="card">
<h3>Selected Product</h3>
<div class="value" id="product">-</div>
</div>

<div class="card">
<h3>Product Location</h3>
<div class="value" id="location">-</div>
</div>

</div>

<div class="status">

<h2>Shopping Cart</h2>

<table>

<thead>
<tr>
<th>Product</th>
<th>Price</th>
<th>Quantity</th>
<th>Location</th>
<th>Subtotal</th>
</tr>
</thead>

<tbody id="cart"></tbody>

</table>

</div>

<div class="status">

<h2>Activity Status</h2>

<p>Current Screen: <span id="screen">-</span></p>

<p>Last Action: <span id="action">-</span></p>

<p>Checkout Status: <span id="checkout">-</span></p>

<p>Connection: <span id="connection">Connecting...</span></p>

</div>

</div>

<script>

async function updateData() {

try {

let response = await fetch('/api/data');

let data = await response.json();

document.getElementById('items').innerText =
data.totalItems;

document.getElementById('total').innerHTML =
'&#8377;' + data.total;

document.getElementById('product').innerText =
data.selectedProduct;

document.getElementById('location').innerText =
data.location;

document.getElementById('screen').innerText =
data.screen;

document.getElementById('action').innerText =
data.lastAction;

document.getElementById('checkout').innerText =
data.checkoutStatus;

document.getElementById('connection').innerText =
'Connected';

let html = '';

data.cart.forEach(item => {

html += `
<tr>
<td>${item.name}</td>
<td>₹${item.price}</td>
<td>${item.quantity}</td>
<td>${item.location}</td>
<td>₹${item.subtotal}</td>
</tr>
`;

});

document.getElementById('cart').innerHTML =
html || '<tr><td colspan="5">Cart is Empty</td></tr>';

}

catch(error) {

document.getElementById('connection').innerText =
'Disconnected';

}

}

setInterval(updateData,500);

updateData();

</script>

</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  pinMode(UP, INPUT_PULLUP);
  pinMode(DOWN, INPUT_PULLUP);
  pinMode(BACK, INPUT_PULLUP);
  pinMode(REMOVE, INPUT_PULLUP);
  pinMode(SELECT, INPUT_PULLUP);
  pinMode(HOME, INPUT_PULLUP);

  pinMode(BUZZER, OUTPUT);

  oled.begin();

  oled.clearBuffer();
  oled.setFont(u8g2_font_7x14B_tf);
  oled.drawStr(20, 30, "SMART MART");
  oled.drawStr(28, 48, "Starting...");
  oled.sendBuffer();

  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi Connected!");

  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);

  server.on("/api/data", []() {
    server.send(200, "application/json", jsonData());
  });

  server.begin();

  lastAction = "Trolley Ready";

}

// ---------------- LOOP ----------------

void loop() {

  server.handleClient();

  handleButtons();

  showOLED();

  delay(50);
}