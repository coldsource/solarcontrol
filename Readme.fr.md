# Solar Control

[English](Readme.md) · [Français](Readme.fr.md)

**Créé par des passionnés du solaire, propulsé par l’open source.**

Avec des panneaux solaires, une maison peut encore envoyer beaucoup d’électricité sur le réseau, puis en racheter à d’autres moments. Solar Control vous aide à voir où va votre énergie et à mieux utiliser celle que vous produisez.

Le logiciel rassemble la production, la consommation, les batteries et les appareils pilotables dans une même interface. Il aide à automatiser certains usages selon l’énergie disponible chez vous. Il s’adresse aux personnes qui ont déjà une installation solaire et souhaitent en tirer davantage.

<p align="center">
  <img src="doc/screenshots/Home.png" alt="Écran d’accueil de Solar Control" width="280" />
</p>

## Faites travailler votre énergie solaire à la maison

Solar Control associe le suivi détaillé de l’énergie et la domotique. Observez l’évolution de votre production et de votre consommation, puis utilisez ces informations pour choisir quand faire fonctionner vos appareils.

- Suivez la production solaire et la consommation de la maison.
- Gérez ensemble panneaux solaires et batteries, y compris lorsqu’ils sont raccordés par des systèmes distincts.
- Automatisez des équipements flexibles : radiateurs, climatisation, ventilation, chauffe-eau et chargeurs.
- Utilisez des compteurs, relais et capteurs Shelly pour mesurer et piloter les équipements compatibles.
- Consultez les flux d’énergie en temps réel, l’état des appareils et les statistiques historiques depuis une interface web adaptée au mobile.

Sur ma propre installation, j’atteins parfois **98 % d’autoconsommation lors des journées d’été**. C’est un résultat obtenu chez moi, pas une promesse : chaque maison, installation et saison est différente.

## Pensé pour les installations solaires domestiques

Solar Control prend en charge les panneaux solaires, les systèmes de batteries et les appareils pilotables de la maison. Ma propre installation combine huit panneaux avec micro-onduleurs raccordés directement au réseau et six panneaux qui chargent une batterie de 15 kWh. Solar Control est conçu pour gérer ces deux parties ensemble.

Le logiciel fonctionne localement sous Linux et reste léger. C’est un logiciel libre distribué sous [licence GNU GPL v3.0](LICENSE), avec une [interface web séparée](https://github.com/coldsource/solarcontrol-react) utilisable sur téléphone et ordinateur.

## Aperçu

| Vue d’ensemble de l’énergie | Statistiques énergétiques | Pilotage de l’eau chaude |
|:--:|:--:|:--:|
| ![Vue d’ensemble de l’énergie](doc/screenshots/Home.png) | ![Statistiques énergétiques](doc/screenshots/Stats.png) | ![Pilotage de l’eau chaude](doc/screenshots/HWS.png) |

| Configuration des appareils | Réglages |
|:--:|:--:|
| ![Configuration des appareils](doc/screenshots/DeviceConfig.png) | ![Réglages](doc/screenshots/Settings.png) |

## Pour commencer

Solar Control est destiné aux maisons déjà équipées d’une installation solaire. Il fonctionne sous Linux ; un Raspberry Pi 3 ou plus récent constitue un hôte adapté et peu énergivore. Au moins 1 Go de mémoire est recommandé.

Pour les systèmes basés sur Debian, le [programme d’installation de Solar Control](https://github.com/coldsource/solarcontrol-sys) automatise l’installation. La compilation depuis les sources nécessite CMake et un compilateur compatible avec C++20. La compilation de l’interface web nécessite npm.

Solar Control s’appuie principalement sur les appareils Shelly, très présents dans les installations solaires et domotiques. Les modèles pris en charge comprennent :

- Shelly Pro EM et Pro 3EM
- Shelly Pro 3 et Pro 4PM
- Shelly 1PM Gen 3 et 1PM Mini Gen 3
- Shelly Plug S et Plus Uni
- Shelly BLU H&T et H&T Gen 3

## Liens du projet

- [Interface web](https://github.com/coldsource/solarcontrol-react)
- [Scripts d’installation Debian](https://github.com/coldsource/solarcontrol-sys)
- [Code source](https://github.com/coldsource/solarcontrol)
