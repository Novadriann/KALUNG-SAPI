#include "DFRobot_BNO055.h"
#include "Wire.h"

typedef DFRobot_BNO055_IIC BNO;

BNO bno(&Wire, 0x28);  // I2C address 0x28 (sesuai hasil scan kamu)

// fungsi buat menampilkan status terakhir sensor
void printLastOperateStatus(BNO::eStatus_t eStatus)
{
  switch(eStatus) {
    case BNO::eStatusOK: Serial.println("everything ok"); break;
    case BNO::eStatusErr: Serial.println("unknown error"); break;
    case BNO::eStatusErrDeviceNotDetect: Serial.println("device not detected"); break;
    case BNO::eStatusErrDeviceReadyTimeOut: Serial.println("device ready time out"); break;
    case BNO::eStatusErrDeviceStatus: Serial.println("device internal status error"); break;
    default: Serial.println("unknown status"); break;
  }
}

void setup()
{
  Serial.begin(115200);

  // ⬇️ Inisialisasi I2C pada pin ESP32-C3 kamu (SDA=8, SCL=9)
  Wire.begin(8, 9);
  delay(100);

  bno.reset();

  while (bno.begin() != BNO::eStatusOK) {
    Serial.println("BNO055 begin failed!");
    printLastOperateStatus(bno.lastOperateStatus);
    delay(2000);
  }

  Serial.println("✅ BNO055 begin success!");
}

#define printAxisData(sAxis) \
  Serial.print(" x: "); \
  Serial.print(sAxis.x); \
  Serial.print(" y: "); \
  Serial.print(sAxis.y); \
  Serial.print(" z: "); \
  Serial.println(sAxis.z)

void loop()
{
  BNO::sAxisAnalog_t sAccAnalog, sMagAnalog, sGyrAnalog, sLiaAnalog, sGrvAnalog;
  BNO::sEulAnalog_t  sEulAnalog;
  BNO::sQuaAnalog_t  sQuaAnalog;

  sAccAnalog = bno.getAxis(BNO::eAxisAcc);
  sMagAnalog = bno.getAxis(BNO::eAxisMag);
  sGyrAnalog = bno.getAxis(BNO::eAxisGyr);
  sLiaAnalog = bno.getAxis(BNO::eAxisLia);
  sGrvAnalog = bno.getAxis(BNO::eAxisGrv);
  sEulAnalog = bno.getEul();
  sQuaAnalog = bno.getQua();

  Serial.println();
  Serial.println("======== analog data print start ========");
  Serial.print("acc analog: (mg)       "); printAxisData(sAccAnalog);
  Serial.print("mag analog: (uT)       "); printAxisData(sMagAnalog);
  Serial.print("gyr analog: (dps)      "); printAxisData(sGyrAnalog);
  Serial.print("lia analog: (mg)       "); printAxisData(sLiaAnalog);
  Serial.print("grv analog: (mg)       "); printAxisData(sGrvAnalog);
  Serial.print("eul analog: (deg)      ");
  Serial.print(" head: "); Serial.print(sEulAnalog.head);
  Serial.print(" roll: "); Serial.print(sEulAnalog.roll);
  Serial.print(" pitch: "); Serial.println(sEulAnalog.pitch);
  Serial.print("qua analog: (no unit)  ");
  Serial.print(" w: "); Serial.print(sQuaAnalog.w);
  printAxisData(sQuaAnalog);
  Serial.println("======== analog data print end  ========");
  delay(1000);
}
