#include <Wire.h>
#include <Emakefun_MotorDriver.h>
#include <PS2X_lib.h>

// 確保 S1~S6 對應 PCA9685 通道 0~5
#ifndef S1
#define S1 0
#define S2 1
#define S3 2
#define S4 3
#define S5 4
#define S6 5
#endif

#define PS2_DAT     12
#define PS2_CMD     11
#define PS2_SEL     10
#define PS2_CLK     13

Emakefun_MotorDriver mMotorDriver = Emakefun_MotorDriver(0x60);
PS2X ps2x;

Emakefun_DCMotor *DCmotor_1 = mMotorDriver.getMotor(1);
Emakefun_DCMotor *DCmotor_2 = mMotorDriver.getMotor(2);
Emakefun_DCMotor *DCmotor_3 = mMotorDriver.getMotor(3);
Emakefun_DCMotor *DCmotor_4 = mMotorDriver.getMotor(4);

int LstickXvalue = 128;
int LstickYvalue = 128;
int RstickXvalue = 128;
int ps2_error_code;

// 雙參數 setPWM 輸出穩定高低電位給 L298N (0 ~ 4095)
void setS_Pin(uint8_t pin, bool state) {
  if (state) {
    mMotorDriver.setPWM(pin, 4095); // 穩定 HIGH
  } else {
    mMotorDriver.setPWM(pin, 0);    // 穩定 LOW
  }
}

// 輔助輸出 S1 ~ S6 (外接 L298N)
void EtcA_motor() {
  setS_Pin(S1, HIGH);
  setS_Pin(S2, LOW);
}
void ReverseEtcA_motor() {
  setS_Pin(S1, LOW);
  setS_Pin(S2, HIGH);
}
void StopEtcA_motor() {
  setS_Pin(S1, LOW);
  setS_Pin(S2, LOW);
}

void EtcB_motor() {
  setS_Pin(S3, HIGH);
  setS_Pin(S4, LOW);
}
void ReverseEtcB_motor() {
  setS_Pin(S3, LOW);
  setS_Pin(S4, HIGH);
}
void StopEtcB_motor() {
  setS_Pin(S3, LOW);
  setS_Pin(S4, LOW);
}

void EtcC_motor() {
  setS_Pin(S5, HIGH);
  setS_Pin(S6, LOW);
}
void ReverseEtcC_motor() {
  setS_Pin(S5, LOW);
  setS_Pin(S6, HIGH);
}
void StopEtcC_motor() {
  setS_Pin(S5, LOW);
  setS_Pin(S6, LOW);
}

// 底盤移動函式
void forward() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(FORWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(FORWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(FORWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(FORWARD);
}

void backward() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(BACKWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(BACKWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(BACKWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(BACKWARD);
}

void lefturn() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(BACKWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(BACKWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(FORWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(FORWARD);
}

void righturn() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(FORWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(FORWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(BACKWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(BACKWARD);
}

void stopMoving() {
  DCmotor_1->run(BRAKE);
  DCmotor_2->run(BRAKE);
  DCmotor_3->run(BRAKE);
  DCmotor_4->run(BRAKE);
}

// 右側移 D4
void D4() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(FORWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(BACKWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(BACKWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(FORWARD);
}

// 左側移 D6
void D6() {
  DCmotor_1->setSpeed(200); DCmotor_1->run(BACKWARD);
  DCmotor_2->setSpeed(200); DCmotor_2->run(FORWARD);
  DCmotor_3->setSpeed(200); DCmotor_3->run(FORWARD);
  DCmotor_4->setSpeed(200); DCmotor_4->run(BACKWARD);
}

void setup() {
  Serial.begin(9600);

  int err = ps2x.config_gamepad(PS2_CLK, PS2_CMD, PS2_SEL, PS2_DAT, false, false);
  if (err == 0) {
    Serial.println("PS2 連線成功！");
  } else {
    Serial.print("PS2 連線異常，錯誤碼: ");
    Serial.println(err);
  }

  mMotorDriver.begin(1600);

  stopMoving();
  StopEtcA_motor();
  StopEtcB_motor();
  StopEtcC_motor();
}

void loop() {
  ps2_error_code = ps2x.read_gamepad(false, 0);

  if (ps2_error_code == 1) {
    // 讀取左右搖桿數值
    LstickXvalue = ps2x.Analog(PSS_LX);
    LstickYvalue = ps2x.Analog(PSS_LY);
    RstickXvalue = ps2x.Analog(PSS_RX);

    bool yActive = false;
    bool xActive = false;
    bool turnActive = false;

    // 1. 左搖桿前後：前進 / 後退
    if (LstickYvalue <= 112) {
      forward();
      yActive = true;
    } else if (LstickYvalue >= 142) {
      backward();
      yActive = true;
    }

    // 2. 左搖桿左右：左側移 (D6) / 右側移 (D4)
    if (LstickXvalue <= 112) {
      D6();
      xActive = true;
    } else if (LstickXvalue >= 142) {
      D4();
      xActive = true;
    }

    // 3. 右搖桿左右：原地左轉 / 右轉
    if (RstickXvalue <= 112) {
      lefturn();
      turnActive = true;
    } else if (RstickXvalue >= 142) {
      righturn();
      turnActive = true;
    }

    // 搖桿皆回中時停止底盤
    if (!yActive && !xActive && !turnActive) {
      stopMoving();
    }

    // 4. 外接 L298N #1 (S1, S2)：L1 正轉 / L2 反轉
    if (ps2x.Button(PSB_L1)) {
      EtcA_motor();
    } else if (ps2x.Button(PSB_L2)) {
      ReverseEtcA_motor();
    } else {
      StopEtcA_motor();
    }

    // 5. 外接 L298N #1 (S3, S4)：R1 正轉 / R2 反轉
    if (ps2x.Button(PSB_R1)) {
      EtcB_motor();
    } else if (ps2x.Button(PSB_R2)) {
      ReverseEtcB_motor();
    } else {
      StopEtcB_motor();
    }

    // 6. 外接 L298N #2 (S5, S6)：△ 三角形正轉，放開停止
    if (ps2x.Button(PSB_TRIANGLE)) {
      EtcC_motor();
    } else {
      StopEtcC_motor();
    }

  } else {
    stopMoving();
    StopEtcA_motor();
    StopEtcB_motor();
    StopEtcC_motor();
  }

  delay(50);
}