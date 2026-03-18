

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SensirionI2cScd4x.h>
#include <Adafruit_BMP085.h>

#define SD_CS 10

SensirionI2cScd4x scd41;
Adafruit_BMP085 bmp;

File logfile;

unsigned long lastSampleTime = 0;
unsigned long lastSaveTime = 0;

const unsigned long SAMPLE_INTERVAL = 5000;   // 5 seconds
const unsigned long SAVE_INTERVAL   = 60000;  // 1 minute

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

int16_t error;
char errorMessage[64];

// ---------------------------
// Open log file
// ---------------------------
bool openLogFile() {
  logfile = SD.open("data.csv", FILE_WRITE);

  if (!logfile) {
    Serial.println("ERROR,sd_open_failed");
    return false;
  }

  return true;
}

// ---------------------------
// Close log file
// ---------------------------
void closeLogFile() {
  if (logfile) {
    logfile.flush();
    logfile.close();
    Serial.println("INFO,sd_file_closed");
  }
}

// ---------------------------
// Write one CSV line
// ---------------------------
void writeLogLine(unsigned long t, uint16_t co2, float scdTemp, float humidity, float bmpTemp, long pressure) {
  // Serial print for troubleshooting
  Serial.print(t);
  Serial.print(",");
  Serial.print(co2);
  Serial.print(",");
  Serial.print(scdTemp, 2);
  Serial.print(",");
  Serial.print(humidity, 2);
  Serial.print(",");
  Serial.print(bmpTemp, 2);
  Serial.print(",");
  Serial.println(pressure);

  // Write to SD if file is open
  if (logfile) {
    logfile.print(t);
    logfile.print(",");
    logfile.print(co2);
    logfile.print(",");
    logfile.print(scdTemp, 2);
    logfile.print(",");
    logfile.print(humidity, 2);
    logfile.print(",");
    logfile.print(bmpTemp, 2);
    logfile.print(",");
    logfile.println(pressure);
  } else {
    Serial.println("ERROR,logfile_not_open");
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("INFO,starting");

  Wire.begin();

  // ---------------------------
  // SCD41 setup
  // ---------------------------
  Serial.println("INFO,init_scd41");

  scd41.begin(Wire, SCD41_I2C_ADDR_62);

  scd41.stopPeriodicMeasurement();
  scd41.reinit();

  scd41.setAutomaticSelfCalibrationEnabled(false); // Turn off automatic self calibration

  error = scd41.startPeriodicMeasurement();

  error = scd41.startPeriodicMeasurement();
  if (error != NO_ERROR) {
    Serial.println("ERROR,scd41_start_failed");
  } else {
    Serial.println("INFO,scd41_ready");
  }

  // ---------------------------
  // BMP180 setup
  // ---------------------------
  Serial.println("INFO,init_bmp180");

  if (!bmp.begin()) {
    Serial.println("ERROR,bmp180_not_detected");
  } else {
    Serial.println("INFO,bmp180_ready");
  }

  // ---------------------------
  // SD setup
  // ---------------------------
  Serial.println("INFO,init_sd");

  if (!SD.begin(SD_CS)) {
    Serial.println("ERROR,sd_begin_failed");
  } else {
    Serial.println("INFO,sd_ready");

    // Write header only if file does not exist yet
    if (!SD.exists("data.csv")) {
      File headerFile = SD.open("data.csv", FILE_WRITE);
      if (headerFile) {
        headerFile.println("millis,co2,temp_scd,humidity,temp_bmp,pressure");
        headerFile.close();
        Serial.println("INFO,csv_header_written");
      } else {
        Serial.println("ERROR,csv_header_write_failed");
      }
    }

    openLogFile();
  }

  lastSampleTime = millis();
  lastSaveTime = millis();

  Serial.println("INFO,setup_complete");
}

void loop() {
  unsigned long now = millis();

  // ---------------------------
  // Sample every 5 seconds
  // ---------------------------
  if (now - lastSampleTime >= SAMPLE_INTERVAL) {
    lastSampleTime = now;

    uint16_t co2 = 0;
    float scdTemp = 0.0;
    float humidity = 0.0;
    float bmpTemp = 0.0;
    long pressure = 0;
    bool dataReady = false;

    scd41.getDataReadyStatus(dataReady);

    if (!dataReady) {
      Serial.println("INFO,scd41_not_ready");
    } else {
      error = scd41.readMeasurement(co2, scdTemp, humidity);

      if (error != NO_ERROR) {
        Serial.println("ERROR,scd41_read_failed");
      } else {
        bmpTemp = bmp.readTemperature();
        pressure = bmp.readPressure();

        writeLogLine(now, co2, scdTemp, humidity, bmpTemp, pressure);
      }
    }
  }

  // ---------------------------
  // Save and close every minute
  // ---------------------------
  if (now - lastSaveTime >= SAVE_INTERVAL) {
    lastSaveTime = now;

    Serial.println("INFO,saving_to_sd");

    closeLogFile();

    // reopen right away so logging continues
    if (openLogFile()) {
      Serial.println("INFO,sd_file_reopened");
    }
  }
}






