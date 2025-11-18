# Projet Arduino MKR IoT Carrier - API Météo

Ce programme affiche la température, pression et humidité lues sur une API REST (station météo 3iL) en fonction des boutons tactiles du MKR IoT Carrier.

### Boutons :
- Bouton 2 (bleu) : Humidité
- Bouton 3 (rouge) : Température
- Bouton 4 (vert) : Pression

### API utilisée :
`http://meteorestsrvmobile.lab3il.fr/RestServiceMeteo.svc/json/{param}`
- 1 = température
- 2 = pression
- 3 = humidité
