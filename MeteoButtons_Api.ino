#include <WiFiNINA.h>
#include <Arduino_MKRIoTCarrier.h>

MKRIoTCarrier carrier;

// --- Wi-Fi ---
char ssid[] = "Houston";
char pass[] = "cedric10";

int status = WL_IDLE_STATUS;
IPAddress ipLocal;

// --- Météo 3iL ---
WiFiClient meteoClient;
const char* METEO_HOST = "meteorestsrvmobile.lab3il.fr";

// --- Affichage bouton ---
bool showingMsg = false;          // est-ce qu’on affiche un écran spécial ?
unsigned long msgEndTime = 0;     // moment où on doit revenir en noir

// =====================================================
// Lit une valeur de la station météo 3iL
// param = 1 -> température
// param = 2 -> pression
// param = 3 -> humidité
// =====================================================
float readMeteoValue(int param) {
  if (!meteoClient.connect(METEO_HOST, 80)) {
    Serial.println("Connexion au service meteo : ECHEC");
    return NAN;
  }

  // Requête HTTP GET
  meteoClient.print("GET /RestServiceMeteo.svc/json/");
  meteoClient.print(param);
  meteoClient.println(" HTTP/1.0");
  meteoClient.print("Host: ");
  meteoClient.println(METEO_HOST);
  meteoClient.println("Connection: close");
  meteoClient.println();      // ligne vide

  meteoClient.flush();

  // Réponse complète
  String resp = meteoClient.readString();
  meteoClient.stop();

  Serial.println("Reponse brute :");
  Serial.println(resp);

  // On isole ce qui est entre { et }
  int idxStart = resp.indexOf('{');
  int idxEnd   = resp.lastIndexOf('}');
  if (idxStart < 0 || idxEnd <= idxStart) {
    Serial.println("ERREUR parse: accolades non trouvees");
    return NAN;
  }

  String inside = resp.substring(idxStart + 1, idxEnd);
  // Exemple: "Temperature":14.4

  int idxColon = inside.indexOf(':');
  if (idxColon < 0) {
    Serial.println("ERREUR parse: ':' non trouve");
    return NAN;
  }

  // Tout ce qui est après les deux-points = valeur
  String valueStr = inside.substring(idxColon + 1);
  valueStr.trim();
  valueStr.replace("\"", "");

  Serial.print("Valeur extraite : ");
  Serial.println(valueStr);

  return valueStr.toFloat();
}

// =====================================================
// Affiche l’écran coloré avec le texte + valeur
// =====================================================
void showMeteoScreen(uint16_t bgColor, const char *label, float value, const char *unit) {
  carrier.display.fillScreen(bgColor);
  carrier.display.setTextColor(ST77XX_WHITE);
  carrier.display.setTextSize(2);

  // Titre (label)
  carrier.display.setCursor(40, 80);
  carrier.display.print(label);

  // Valeur
  carrier.display.setCursor(40, 120);
  carrier.display.print(value, 1);
  if (unit != nullptr) {
    carrier.display.print(" ");
    carrier.display.print(unit);
  }

  showingMsg = true;
  msgEndTime = millis() + 4000;   // afficher pendant 4 secondes
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { }
  Serial.println("Fct setup terminé");

  // Initialisation du carrier (écran + boutons tactiles)
  carrier.begin();
  carrier.display.fillScreen(ST77XX_BLACK);

  // Connexion WiFi
  while (status != WL_CONNECTED) {
    Serial.print("Tentative de connexion au reseau : ");
    Serial.println(ssid);
    status = WiFi.begin(ssid, pass);
    delay(10000);
  }

  // Connecté : IP + infos
  ipLocal = WiFi.localIP();
  Serial.println("\nConnexion Wi-Fi reussie !");
  Serial.print("Adresse IP : ");
  Serial.println(ipLocal);
}

void loop() {
  // 1) Mise à jour des boutons tactiles
  carrier.Buttons.update();

  // Bouton 2 -> humidité (param 3, fond bleu)
  if (carrier.Buttons.onTouchDown(TOUCH1)) {
    float hum = readMeteoValue(3);         // 3 = humidité
    if (!isnan(hum)) {
      showMeteoScreen(ST77XX_BLUE, "Humidite", hum, "%");
    } else {
      showMeteoScreen(ST77XX_BLUE, "Erreur", 0, "");
    }
  }

  // Bouton 3 -> temperature (param 1, fond rouge)
  if (carrier.Buttons.onTouchDown(TOUCH2)) {
    float temp = readMeteoValue(1);        // 1 = temperature
    if (!isnan(temp)) {
      showMeteoScreen(ST77XX_RED, "Temperature", temp, "C");
    } else {
      showMeteoScreen(ST77XX_RED, "Erreur", 0, "");
    }
  }

  // Bouton 4 -> pression (param 2, fond vert)
  if (carrier.Buttons.onTouchDown(TOUCH3)) {
    float press = readMeteoValue(2);       // 2 = pression
    if (!isnan(press)) {
      showMeteoScreen(ST77XX_GREEN, "Pression", press, "hPa");
    } else {
      showMeteoScreen(ST77XX_GREEN, "Erreur", 0, "");
    }
  }

  // 2) Gestion de la durée d’affichage (4 s)
  if (showingMsg && (millis() >= msgEndTime)) {
    carrier.display.fillScreen(ST77XX_BLACK);
    showingMsg = false;
  }

  // Eviter de trop bloquer la boucle
  delay(50);
}
