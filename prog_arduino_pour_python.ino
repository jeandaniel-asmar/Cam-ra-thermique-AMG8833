#include <Wire.h>                                             // Bibliothèque pour la communication I2C

# define ADR_AMG8833 0x68                                     // Adresse I2C du capteur thermique AMG8833

# define ADR_StartDataL 0x80                                  //Pixel 1 Output Value (Lower Level)  que l'on va garder pour la suite des pixels
# define ADR_StartDataH 0x81                                  //Pixel 1 Output Value (Upper Level)  que l'on va garder pour la suite des pixels

# define ADR_PCTL 0x00                                        //Set operating mode（Normal, Sleep etc.）
# define ADR_RST 0x01                                         //Software Reset
# define ADR_FPSC 0x02                                        //Frame rate pour les fps

float pixels[64];                                             // Tableau pour stocker les températures en °C

void setup() {
  
  // Initialisation de la communication série
  // Permet d'afficher les données sur le moniteur série
  Serial.begin(115200);
  Wire.begin();                                              // Initialisation du bus I2C pour communiquer avec le capteur thermique
  
 // -------- CONFIGURATION DU CAPTEUR --------

 // Mise en mode normal (sortie du mode sleep)
  I2C_write_8(ADR_PCTL, 0x00);                               // On écrit 0x00 dans le registre PCTL (Power Control Register) pour le debut du fonctionnement du programme
  delay(100);                                                 // temps pour stabilisation

  // Reset logiciel du capteur
  I2C_write_8(ADR_RST, 0x3F);                                // 0x3F dans le registre RST pour forcer une réinitialisation du capteur
  delay(100);                                                // temps pour stabilisation

  // 10 FPS
  I2C_write_8(ADR_FPSC, 0x00);                                // 0x00 correspond au mode 10 FPS pour l’AMG8833
  delay(100);                                                 // temps d'attente apres le test
}


void loop() {

  // float pixels[64]; rappel du tableau pixels
  // Lire tous les pixels en 16 bits et convertir
  for (int i = 0; i < 64; i++) {
    unsigned short raw = I2C_read_16(ADR_StartDataL + i * 2); // lecture 16 bits, chaque pixels occupe 2 octets donc i*2 pour decaler
    int16_t temp_int = CA2_16bits_to_dec(raw);                // conversion complément à 2  --> position 11 pour ce capteur car sur 12 bits utilisé sur les 16 bits
    pixels[i] = temp_int * 0.25;                              // Conversion en °C (AMG8833: 0.25°C/LSB)
  
if (Serial.available() > 0) {

    char cmd = Serial.read();                                 //ou .readUntil pour un string, sinon .read pour le char
  
  // Si l'utilisateur envoie 'R'
    if (cmd == 'R') {

      Serial.println("OK");                                   // confirmation : "OK"

    // -------- ENVOI DES 64 PIXELS --------
    // On parcourt le tableau contenant les températures

      for(int i=0;i<64;i++){
        Serial.print(pixels[i]);

        //Ajout d'une virgule apres chaque resultat
        if(i<63){
          Serial.print(",");
        }
      }

      Serial.println();                                       // Retour à la ligne après l'envoi complet
    }
  }
  }

  // Affichage de la matrice 8x8 des resultats

  //Boucle for pour parcourir les lignes et les colonnes matrice 
  /*for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      int index = row * 8 + col;                                // Conversion des coordonnées row et col
      Serial.print(pixels[index], 2);                           // 2 décimales
      Serial.print("\t");                                       // pour la tabulation entre chaque resultat
    }
    Serial.println();
  }
  Serial.println();*/

  //Serial.print("DATA:");                                      // sans espaces pour mettre un saut de 5 uniquement
  for(int i=0;i<63;i++)
  {
    Serial.print(pixels[i]);
    Serial.print(",");                                          // "," pour séparateur 
  }
  Serial.println(pixels[63]);

  //delay(500);                                                   // Rafraîchissement toutes les 0,5s pour limiter la fréquence d'affichage (évite de saturer le port série)


}

//--------------------------------  Fonction I2C_write_8 ------------------------------------------// 
// Ecrit une commande de un Byte (8 bits) dans un registre du capteur .
// Paramètres (type byte): reg (adresse du registre), com (la commande). Ne renvoie rien (void)

void I2C_write_8(byte reg, byte com) {

  Wire.beginTransmission(ADR_AMG8833);          // ouverture de la communication (Start + Adr_W)
  Wire.write(reg);                              // adresse du registre à écrire (SUB)
  Wire.write(com);                              // commande à écrire
  Wire.endTransmission();                       // Transmission SUB + com + Stop (endTransmission()=Stop)
}


// --------------------------------  Fonction I2C_read_8 -------------------------------------------- 
// lit une donnée de un Byte (8 bits) dans un registre du capteur.
// Paramètre : reg (le registre, de type byte). Renvoie data8 (la donnée, de type byte).

byte I2C_read_8(byte reg) {
    Wire.beginTransmission(ADR_AMG8833);        // ouverture de la communication  (Start + Adr_W)
    Wire.write(reg);                            // adresse du registre à écrire (SUB)
    Wire.endTransmission(false);                // Transmission SUB + Restart (endTransmission(false)=Restart) 
    Wire.requestFrom(ADR_AMG8833, 1);          // Adr_R + demande à lire 1 byte
    while (Wire.available() != 1);              // on s'assure que le byte est disponible
    byte data8 = Wire.read();                   // lecture de la data à l'adresse reg et stockage dans data8 
    return data8;                               // la fonction retourne data8

}

/* --------------------------------  Fonction I2C_read_16 ---------------------------------------------- */
// lit deux données de un Byte (2x8 bits) dans deux registres successifs du capteur (reg, reg+1).
// Paramètre : reg (le 1er registre, de type byte). Renvoie data16 (la donnée, de type unsigned short).

unsigned short I2C_read_16(byte reg) {

    Wire.beginTransmission(ADR_AMG8833);        // ouverture de la communication  (Start + Adr_W)
    Wire.write(reg);                            // adresse du registre (SUB)
    Wire.endTransmission(false);                // Transmission SUB + Restart (endTransmission(false)=Restart)  
    Wire.requestFrom(ADR_AMG8833, 2);           // Adr_R + demande à lire 2 bytes
    while (Wire.available() != 2);              // on s'assure que les 2 bytes sont disponibles   
    byte data_L = Wire.read();                  // Poids faible à l'adresse reg (+ auto-incrément ?)
    byte data_H = Wire.read();                  // poids fort à  l'adresse reg+1
    // Deux remarques : 
    //  1- l'auto-incrémentation n'est pas toujours automatique. Il faut l'activer pour certains capteurs
    //  2- l'ordre n'est pas toujours reg->data_L, reg+1->data_H. Il faut voir ça dans la doc du capteur.
    
    // Reconstitution de la data 16 bits (unsigned short (2 bytes) pour data 16 bits)
    unsigned short data16 = (unsigned short) data_H << 8;   // poids fort : data_H -> data16[15:8]
    data16 |= data_L;                                       // poids faible : data_L -> data16[7:0]
    return data16;                               // la fonction retourne data16
}

/* ---------------  Fonction CA2_16bits_to_dec ---------------- */
// Transforme une donnée en complément à 2 sur 16 bits en un entier signé.
// paramètre : CA2_16 (la donnée 16 bits en complément à 2). Renvoie RES_DEC (entier signé)
// (certains capteurs renvoient les data en complément à 2 sur 16 bits ou sur un nombre de bits < 16)

int CA2_16bits_to_dec(unsigned short CA2_16) {

  int RES_DEC;                                // Résultat en décimal signé

    if (bitRead(CA2_16, 11) == 0){            // Bit15=0 (MSB=0) ==> Nombre positif  //position 11 pour ce capteur car sur 12 bits utilisé sur les 16 bits
       RES_DEC = CA2_16;                      // Rien à faire, on recopie
    }
    else {                                    // Bit15=1 (MSB=1) => Nombre négatif
       RES_DEC = -1 * (int) (~CA2_16 + 1);    // CA2_16 vers entier négatif (~= Not, 1<->0)
       RES_DEC = RES_DEC | 0x0FFF;
    } 
    return RES_DEC;                           // La fonction retourne RES_DEC (entier signé)

//Remarque : 
//  Si la data 16 bits est donnée en complément à 2 sur un nombre de bits inférieur à 16
//  (par exemple 12 bits), il faut alors appliquer un masque pour remettre à "0" les bits de poids 
//  fort mis à "1" par le ~CA2_16 (pour CA2 sur 12 bits, il faut remettre à 0 les bits b15 à b12),
//  sinon le résultat est faux. Pour 12 bits, le bitread porte sur le bit 11.

}




