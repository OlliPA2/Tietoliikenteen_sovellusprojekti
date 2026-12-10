import mysql.connector
from dotenv import load_dotenv
import os
import csv
from pathlib import Path

load_dotenv()

# CSV tallennetaan koneoppimisen kansioon, josta opetusskriptit sen lukevat
CSV_TIEDOSTO = Path(__file__).resolve().parent.parent / "koneoppiminen" / "kiihtyvyysdata_mysql.csv"

DB_HOST = os.getenv("DB_HOST")
DB_PORT = int(os.getenv("DB_PORT", 3306))
DB_NAME = os.getenv("DB_NAME")
DB_USER = os.getenv("DB_USER")
DB_PASSWORD = os.getenv("DB_PASSWORD")

yhteys = None

try:
    yhteys = mysql.connector.connect(
        host=DB_HOST,
        port=DB_PORT,
        database=DB_NAME,
        user=DB_USER,
        password=DB_PASSWORD
    )

    print("Yhteys MySQL-tietokantaan onnistui!")

    kursori = yhteys.cursor()

    kysely = """
        SELECT sensorvalue_a, sensorvalue_b, sensorvalue_c, sensorvalue_d
        FROM rawdata
    """

    kursori.execute(kysely)

    sarakkeet = [sarake[0] for sarake in kursori.description]

    rivit = kursori.fetchall()

    with open(
        CSV_TIEDOSTO,
        "w",
        newline="",
        encoding="utf-8-sig"
    ) as tiedosto:

        kirjoittaja = csv.writer(tiedosto)

        kirjoittaja.writerow(sarakkeet)
        kirjoittaja.writerows(rivit)

    print("Mittaukset haettu onnistuneesti")
    print("Haettuja rivejä:", len(rivit))
    print("Tallennettu tiedostoon", CSV_TIEDOSTO)

except mysql.connector.Error as virhe:
    print("MySQL-yhteydessä tapahtui virhe:", virhe)

except Exception as virhe:
    print("Virhe:", virhe)

finally:
    if yhteys is not None and yhteys.is_connected():
        kursori.close()
        yhteys.close()
        print("Tietokantayhteys suljettu.")