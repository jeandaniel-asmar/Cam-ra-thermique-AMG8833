
#programme python qui affiche une caméra thermique en temps réel

import serial                                               # Importation de la communication série avec l'Arduino (pour comuniquer)
import numpy as np
import matplotlib.pyplot as plt
import time
#from scipy.ndimage import zoom


#Ouverture du port série de l'Arduino (adapter COM si besoin)
portserie = serial.Serial('COM3',baudrate=115200,timeout=2)

time.sleep(0.05)                                            # time sleep pour attendre le reset de l'Arduino et lui laisser le temps de redemarrer

#pour savoir si ils sont coordonné il faut une boucle dans boucle loop et une boucle dans le python
def get_data(portserie):
    portserie.reset_input_buffer()                          # pour le vidage du buffer dans la fonction
    portserie.write(b'R')                                   # demande de confirmation

    confirmation = portserie.readline().decode().strip()
    #print("recu:", confirmation)                           #affichage  de la confirmation / debug si besoin

    if confirmation == "OK":

        ligne = portserie.readline().decode().strip()        # Lecture de la ligne  dans le code arduino contenant les 64 valeurs

        valeurs = [float(x) for x in ligne.split(",")]       # "valeurs" pour la conversion de la chaîne de caractères en liste de float

        # Transformation en matrice 8x8 qui va afficher les valeurs(format du capteur AMG8833)
        matrice = np.array(valeurs).reshape(8,8)

        #on inverse la matrice comme indique dans la doc

        matrice = np.flipud(matrice) # de haut en bas 
        matrice = np.fliplr(matrice) # de gauche a droite

        return matrice
    else:
        return None                                                                 # Si pas de confirmation, on retourne None

  
#matrice = get_data(portserie)
#print(matrice)

plt.ion()                                                                           # pour le mode interactif

fig, ax = plt.subplots()
data=np.zeros((8,8))                                                                # pour reinitialisé la matrice pour un affichage constant

#"coolwarm" / inferno 
image = ax.imshow(data, cmap='inferno', interpolation='bicubic', vmin=10, vmax=35) #bicubic : lissage encore plus doux, courbes plus naturelles
plt.colorbar(image, ax=ax, label="Temperature en °C")                              # Parametre du schéma
ax.set_title("AMG8833 Caméra thermique PRO0403")

# -------- BOUCLE PRINCIPALE --------

while True:
# Lecture des données du capteur
    matrice = get_data(portserie)

    if matrice is not None:

        #matrice = zoom(matrice, 8)                 # interpolation 8x8 → 64x64 pour un affichage plus poussé
        image.set_data(matrice)
        plt.pause(0.01)                             # Petite pause qui stabilise la lecture (ou 0.05 pour 20Hz)