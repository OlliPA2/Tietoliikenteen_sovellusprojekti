# Tietoliikenteen sovellusprojekti

Kiihtyvyysanturin asennon tunnistaminen koneoppimisella.

Projektissa nRF5340DK mittaa kolmiakselisen kiihtyvyysanturin arvot ja lähettää ne Bluetooth Low Energyllä Raspberry Pi:lle. Raspberry tallentaa tulokset MySQL tietokantaan. Kerätyllä datalla opetetaan Pythonilla kaksi luokittelijaa (K-means ja random forest). Koulutuksen lopputulokset siirretään takaisin nRF5340DK:lle C-koodiksi. Lopputuloksena on siis se, että laite tunnistaa lopulta itse, mihin kuudesta suunnasta anturi osoittaa.

## Arkkitehtuuri

<p>
  <img width="188" height="427" alt="Arkkitehtuurikuva: nRF5340 → Bluetooth LE → Raspberry Pi → TCP/IP → MySQL-palvelin ↔ oma tietokone" src="https://github.com/user-attachments/assets/16df7566-103e-4044-8c37-0dc7cffe3da7" />
</p>

| Vaihe                             | Yhteys                      | Toteutus                                                                                                                                         |
| --------------------------------- | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| 1. nRF5340DK -> Raspberry Pi      | Bluetooth LE                | [`nRF BLE toteutus`](nordicSC/l4_e2), [`ble_accel.py`](raspberry/ble_accel.py)                                                                   |
| 2. Raspberry Pi -> MySQL-palvelin | TCP/IP (MySQL Connector)    | [`ble_accel.py`](raspberry/ble_accel.py)                                                                                                         |
| 3. MySQL-palvelin -> oma kone     | MySQL, HTTP GET, TCP-socket | [`hae_data_csv.py`](local/hae_data_csv.py), [`measurement.php`](palvelin/measurement.php), [`tcp_client.py`](local/tcp_client.py)                |
| 4. Oma kone -> nRF5340DK          | opetetut arvot h tiedostoon | [`keskipisteet.h`](nordicSC/TL_Project_Week6/src/keskipisteet.h), [`random_forest_model.h`](nordicSC/TL_Project_Week6/src/random_forest_model.h) |

## Laitteisto ja kytkennät

- Nordic Semiconductor nRF5340DK
- Kolmiakselinen kiihtyvyysanturi
- Raspberry Pi (BLE-vastaanotin)
- Ubuntu Linux -virtuaalipalvelin (Apache, PHP, iptables palomuuri)
- MySQL-tietokanta mittaustuloksille

AD-muunnin muuntaa lukemat millivolteiksi, joten akseleiden arvot ovat noin 1200–1800 mV. Lepotaso on noin 1500 mV, ja maan vetovoima nostaa tai laskee alaspäin osoittavan akselin arvoa noin 300 mV.

### Suunnat

Luokittelijat tunnistavat kuusi suuntaa. nRF alustalla. Suunnat on numeroitu näin:

| Numero | Nimi | Selitys               |
| ------ | ---- | --------------------- |
| 0      | X    | x-akselin arvo suurin |
| 1      | -X   | x-akselin arvo pienin |
| 2      | Y    | y-akselin arvo suurin |
| 3      | -Y   | y-akselin arvo pienin |
| 4      | Z    | z-akselin arvo suurin |
| 5      | -Z   | z-akselin arvo pienin |

## Eteneminen viikoittain

### Viikko 2: Kiihtyvyysanturi ja BLE

- Nordic Academyn Bluetooth Low Energy Fundamentals kurssin "Lesson 4" harjoituksen pohjalta tehtiin ohjelma, joka lähettää mittaukset BLE-notifikaatioina.
- Yhden kokonaisluvun sijaan lähetetään neljä arvoa: X, Y, Z ja suunta.

### Viikko 3: Raspberry Pi, Linux-palvelin ja tietokanta

BLE -> MySQL. [`ble_accel.py`](raspberry/ble_accel.py) ajetaan Raspberry Pi:llä. Se etsii laitteen nimellä `Bleak`-kirjastolla, tilaa notifikaatiot ja kirjoittaa jokaisen näytteen `rawdata` tauluuun:

```bash
python ble_accel.py --scan       # listaa lähellä olevat BLE-laitteet
python ble_accel.py --services   # listaa laitteen palvelut ja characteristicit
python ble_accel.py              # vastaanota dataa ja tallenna tietokantaan
```

#### MySQL datarakenne:

| Sarake          | Sisältö        |
| --------------- | -------------- |
| `id`            | rivin tunniste |
| `sensorvalue_a` | X (mV)         |
| `sensorvalue_b` | Y (mV)         |
| `sensorvalue_c` | Z (mV)         |
| `sensorvalue_d` | suunta         |
| `aika`          | aikaleima      |

Palomuuri. [`palvelin/firewall.bash`](palvelin/firewall.bash) määrittelee Ubuntu-palvelimen iptables-säännöt. Sisään sallitaan loopback, labraverkko (`172.20.240.0/23`), students.oamk.fi-takaovi (`193.167.100.97`), TCP portit 22 (SSH) ja 80 (HTTP), ICMP-ping sekä vastaukset palvelimen omiin yhteyksiin. Kaikki muu liikenne hylätään.

Web-palvelin. Palvelimelle asennettiin `Apache` ja `PHP`. [`measurement.php`](palvelin/measurement.php) hakee kaikki mittaukset tietokannasta ja näyttää ne taulukkona.

Datan haku omalle koneelle. [`hae_data_csv.py`](local/hae_data_csv.py) hakee mittaukset suoraan MySQL-rajapinnasta ja tallentaa ne tiedostoon `koneoppiminen/kiihtyvyysdata_mysql.csv`. Tätä tiedostoa käytetään opetusdatana viikoilla 5 ja 6. Opetusskriptit ajetaan koneoppiminen kansiosta.

### Viikko 4: Rajapinnat ja TCP-socket

[`tcp_client.py`](local/tcp_client.py) avaa TCP-yhteyden porttiin `20000`, lähettää ryhmänumeron palvelimelle, lukee vastausta kunnes palvelin sulkee yhteyden ja tallentaa datan tiedostoon `vastaanotetut_datat.txt`. 

### Viikko 5: K-means-opetus Pythonilla

[`kmeans.ipynb`](koneoppiminen/kmeans.ipynb) on toteutettu ilman valmiita koneoppimiskirjastoja:

1. Arvotaan 6 keskipistettä datan minimi- ja maksimiarvojen väliltä.
2. Lasketaan jokaisen mittauspisteen etäisyys jokaiseen keskipisteeseen. Lähin keskipiste saa pisteen.
3. Lasketaan uudet keskipisteet niille kuuluneiden pisteiden keskiarvona. Jos keskipiste jäi ilman pisteitä, se arvotaan uudelleen.
4. Vaiheita 2–3 toistetaan 10 kierrosta, ja jokaisen kierroksen tilanne piirretään 3D-kuvaksi.

Opetusdatassa on 600 mittausta, 100 kuhunkin suuntaan, ja jokainen keskipiste sai lopussa tasan 100 pistettä. Keskipisteet kirjoitetaan C-taulukoksi kehitysalustaa varten:

```c
const float KESKIPISTEET[6][3] = {
    {1806.85f, 1476.40f, 1483.91f},   // 0: X
    {1202.27f, 1516.60f, 1510.03f},   // 1: -X
    {1553.61f, 1792.74f, 1559.49f},   // 2: Y
    {1465.30f, 1188.10f, 1499.54f},   // 3: -Y
    {1503.30f, 1439.42f, 1809.10f},   // 4: Z
    {1502.47f, 1561.09f, 1208.57f},   // 5: -Z
};
```

### Viikko 6: Luokittelu nRF5340DK:lla

[`nordicSC/TL_Project_Week6`](nordicSC/TL_Project_Week6) koodi pohjautuu kurssin `TL_Project_Week6` repositorioon. Tiedostoon [`confusion.c`](nordicSC/TL_Project_Week6/src/confusion.c) toteutettiin luokittelu ja confusion matrixin keruu.

confusion matrix voidaan toteuttaa joko `K-means` tai `Random Forest` protokollalla:
- **K-means:** mittauksen etäisyys lasketaan kaikkiin kuuteen keskipisteeseen, ja lähin voittaa.
- **Random forest:** [`random_forest.py`](koneoppiminen/random_forest.py) opettaa 10 puun metsän. Data jaetaan 70 % opetukseen ja 30 % testiin. [`export_forest_to_c.py`](koneoppiminen/export_forest_to_c.py) kirjoittaa puut tiedostoon `random_forest_model.h`, jonka `rf_predict()` käy jokaisen puun läpi ja palauttaa enemmistöäänen.

Mittaus:
1. Anturi asetetaan haluttuun asentoon ja valitaan sama suunta napilla 3.
2. Painetaan nappia 4 ja laite tekee 100 mittausta ja luokittelee ne.
3. Toistetaam kaikille kuudelle suunnalle.
4. Painetaan nappia 1 ja laite tulostaa matriisin ja sen perään CSV-lohkon rivien `CSV ALKAA` ja `CSV LOPPUU` väliin.
5. [`confusion_matrix.ipynb`](koneoppiminen/confusion_matrix.ipynb) lukee CSV lohkon sarjaportista ja piirtää siitä kuvan.

## Tulokset

Kumpikin luokittelija ajettiin nRF5340DK:lla, ja jokaiseen suuntaan tehtiin 100 mittausta.

<table>
  <tr>
    <th>K-means</th>
    <th>Random forest (10 puuta)</th>
  </tr>
  <tr>
    <td><img width="420" alt="Confusion matrix, K-means: kaikki 600 mittausta lävistäjällä" src="https://github.com/user-attachments/assets/26405b15-07f4-4b1c-b894-ca82b8650e23" /></td>
    <td><img width="420" alt="Confusion matrix, random forest: kaikki 600 mittausta lävistäjällä" src="https://github.com/user-attachments/assets/f08a6c64-35db-4ac7-82ef-4d30807b1062" /></td>
  </tr>
</table>

| Luokittelija | Oikein luokiteltu | Tarkkuus |
|---|---|---|
| K-means | 600 / 600 | 100 % |
| Random forest | 600 / 600 | 100 % |

Molemmat luokittelijat tunnistivat kaikki mittaukset oikein. Paikallaan olevan anturin kuusi asentoa erottuvat datassa selvästi, koska kussakin asennossa yksi akseli on noin 300 mV lepotason ylä- tai alapuolella. Tulos kertoo siis staattisten asentojen luokittelusta. Jos anturi liikkuisi mittausten aikana, tuloksissa olisi hajontaa.

## Repositorion rakenne

Kansiot vastaavat arkkitehtuurikuvan laitteita. Jokainen kansio sisältää koodin, joka ajetaan kyseisellä laitteella.
