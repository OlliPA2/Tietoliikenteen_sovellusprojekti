#include <zephyr/kernel.h>
#include <math.h>
#include "confusion.h"
#include "adc.h"
#include "keskipisteet.h"
#include "random_forest_model.h"

#define USE_RANDOM_FOREST 0   // 1 = random forest, 0 = k means

/* 
  K-means algorithm should provide 6 center points with
  3 values x,y,z. Let's test measurement system with known
  center points. I.e. x,y,z are supposed to have only values
  1 = down and 2 = up
  
  CP matrix is thus the 6 center points got from K-means algoritm
  teaching process. This should actually come from include file like
  #include "KmeansCenterPoints.h"
  
  And measurements matrix is just fake matrix for testing purpose
  actual measurements are taken from ADC when accelerator is connected.
*/ 

int CP[6][3]={
	               {1,0,0},
						{2,0,0},
						{0,1,0},
						{0,2,0},
						{0,0,1},
						{0,0,2}
};

int measurements[6][3]={
	               {1,0,0},
						{2,0,0},
						{0,1,0},
						{0,2,0},
						{0,0,1},
						{0,0,2}
};

int CM[6][6]= {0};



void printConfusionMatrix(void)
{
	printk("Confusion matrix = \n");
	printk("   cp1 cp2 cp3 cp4 cp5 cp6\n");
	for(int i = 0;i<6;i++)
	{
		printk("cp%d %d   %d   %d   %d   %d   %d\n",i+1,CM[i][0],CM[i][1],CM[i][2],CM[i][3],CM[i][4],CM[i][5]);
	}

   printk("CSV ALKAA\n");
   for(int i = 0;i<6;i++){
      printk("%d,%d,%d,%d,%d,%d\n",CM[i][0],CM[i][1],CM[i][2],CM[i][3],CM[i][4],CM[i][5]);
   }
   printk("CSV LOPPUU\n");
}

int findMin(int taulukko[], int koko) {
  
    int min = taulukko[0];
    int indeksi = 0;
    for (int i = 1; i < koko; i++) {
      
        if (taulukko[i] < min) {
            min = taulukko[i];
            indeksi = i;
        }
    }
    return indeksi;
}

void makeHundredFakeClassifications(void)
{
   /*******************************************
   Jos ja toivottavasti kun teet toteutuksen paloissa eli varmistat ensin,
   että etäisyyden laskenta 6 keskipisteeseen toimii ja osaat valita 6 etäisyydestä
   voittajaksi sen lyhyimmän etäisyyden, niin silloin voit käyttää tätä aliohjelmaa
   varmistaaksesi, että etäisuuden laskenta ja luokittelu toimii varmasti tunnetulla
   itse keksimälläsi sensoridatalla ja itse keksimilläsi keskipisteillä.
   *******************************************/
   printk("Make your own implementation for this function if you need this\n");
}

void makeOneClassificationAndUpdateConfusionMatrix(int direction)
{
   /**************************************
   Tee toteutus tälle ja voit tietysti muuttaa tämän aliohjelman sellaiseksi,
   että se tekee esim 100 kpl mittauksia tai sitten niin, että tätä funktiota
   kutsutaan 100 kertaa yhden mittauksen ja sen luokittelun tekemiseksi.
   **************************************/
   float mittaukset[100][3] = {0};

   if (USE_RANDOM_FOREST){
      printk("Käytössä RandomForest!!!!!!!!!\n");
   }else{
         printk("Käytössä k-means!!!!!!!!!\n");
   }
   int voittaja; 
	for (int i = 0; i < 100; i++) {
	   struct Measurement m = readADCValue();      // YKSI mittaus

      if (USE_RANDOM_FOREST){
         double xyz[3] = {m.x, m.y, m.z};            // rf_predict haluaa taulukon
         voittaja = rf_predict(xyz);             // YKSI luokittelu
      }
      else{
         voittaja = calculateDistanceToAllCentrePointsAndSelectWinner(m.x, m.y, m.z);
      }

      CM[direction][voittaja]++;                  // päivitä matriisi
   }

	printk("100 mittausta kasitelty\n");
}

int calculateDistanceToAllCentrePointsAndSelectWinner(float x,float y,float z)
{
   /***************************************
   Tämän aliohjelma ottaa yhden kiihtyvyysanturin mittauksen x,y,z,
   laskee etäisyyden kaikkiin 6 K-means keskipisteisiin ja valitsee
   sen keskipisteen, jonka etäisyys mittaustulokseen on lyhyin.
   ***************************************/
   int Etaisyydet[6] = {0};
   for (int i=0; i<6; i++){
      float x2 = KESKIPISTEET[i][0];
      float y2 = KESKIPISTEET[i][1];
      float z2 = KESKIPISTEET[i][2];
      
      float x1 = x2 - x;
      float y1 = y2 - y;
      float z1 = z2 - z;
      
      Etaisyydet[i] = sqrt(x1*x1 + y1*y1 + z1*z1);
   }

   int voittaja = findMin(Etaisyydet, 6);

   return voittaja;
}

void resetConfusionMatrix(void)
{
	for(int i=0;i<6;i++)
	{ 
		for(int j = 0;j<6;j++)
		{
			CM[i][j]=0;
		}
	}
}

