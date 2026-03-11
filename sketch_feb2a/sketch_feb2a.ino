#include <Wire.h>

// Пины моторов
#define MOTOR_DIR_L 7
#define MOTOR_DIR_R 4
#define MOTOR_POW_L 6
#define MOTOR_POW_R 5

// Структура команды
struct Command {
  int direction;  // 1-вперед, 2-назад, 3-влево, 4-вправо, 5-стоп
  int speed;      // 0-255
  int duration;   // время в децисекундах (0.1 сек * 10 = целое число)
};

// Очередь команд (кольцевой буфер)
#define QUEUE_SIZE 10
Command commandQueue[QUEUE_SIZE];
volatile int queueHead = 0;
volatile int queueTail = 0;
volatile int queueCount = 0;

// Текущее состояние робота
bool isMoving = false;
Command currentCommand;
unsigned long commandStartTime = 0;
unsigned long lastProcessingTime = 0;
unsigned long lastLoopTime = 0;

void setup() {
  // Настройка пинов
  pinMode(MOTOR_DIR_L, OUTPUT);
  pinMode(MOTOR_DIR_R, OUTPUT);
  pinMode(MOTOR_POW_L, OUTPUT);
  pinMode(MOTOR_POW_R, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  
  // I2C инициализация
  Wire.begin(0x8);
  Wire.onReceive(receiveEvent);
  
  //Serial.begin(9600);
  //Serial.println("Arduino готов к работе");
}

void receiveEvent(int numBytes) {
  if (numBytes >= 3) {
    int command = Wire.read();  // направление
    int speed = Wire.read();    // скорость
    int duration = Wire.read(); // время в децисекундах
    
    // Добавляем команду в очередь
    addCommandToQueue(command, speed, duration);
    
    // Быстро мигаем светодиодом при получении команды
    digitalWrite(LED_BUILTIN, HIGH);
    delay(2);
    digitalWrite(LED_BUILTIN, LOW);
  }
  
  // Очищаем буфер I2C
  while (Wire.available()) {
    Wire.read();
  }
}

void addCommandToQueue(int direction, int speed, int duration) {
  // Проверяем, есть ли место в очереди
  if (queueCount < QUEUE_SIZE) {
    // Создаем команду
    Command cmd;
    cmd.direction = direction;
    cmd.speed = speed;
    cmd.duration = duration;
    
    // Добавляем в очередь (отключаем прерывания для безопасности)
    noInterrupts();
    commandQueue[queueTail] = cmd;
    queueTail = (queueTail + 1) % QUEUE_SIZE;
    queueCount++;
    interrupts();
    
    // Serial.print("Команда добавлена. Направление: ");
    // Serial.print(direction);
    // Serial.print(", скорость: ");
    // Serial.print(speed);
    // Serial.print(", время: ");
    // Serial.print(duration / 10.0);
    // Serial.println(" сек");
    // Serial.print("Команд в очереди: ");
    // Serial.println(queueCount);
  } else {
    // Serial.println("Очередь переполнена!");
  }
}

bool getNextCommand(Command &cmd) {
  if (queueCount > 0) {
    noInterrupts();
    cmd = commandQueue[queueHead];
    queueHead = (queueHead + 1) % QUEUE_SIZE;
    queueCount--;
    interrupts();
    return true;
  }
  return false;
}

void processQueue() {
  unsigned long currentTime = millis();
  
  // Проверяем, движется ли робот
  if (isMoving) {
    // Проверяем, не истекло ли время движения
    unsigned long elapsedTime = currentTime - commandStartTime;
    unsigned long requiredTime = currentCommand.duration * 100; // децисекунды -> миллисекунды
    
    if (elapsedTime >= requiredTime) {
      // Время вышло - останавливаемся
      stopMove();
      isMoving = false;
      //Serial.println("Движение завершено");
    }
  }
  
  // Если робот не движется и есть команды в очереди - начинаем новое движение
  if (!isMoving && queueCount > 0) {
    if (getNextCommand(currentCommand)) {
      startMove(currentCommand);
      isMoving = true;
      commandStartTime = currentTime;
      
      //Serial.print("Начинаю: ");
      //printCommand(currentCommand);
    }
  }
}

void startMove(Command cmd) {
  // Устанавливаем направление
  switch (cmd.direction) {
    case 1: // Вперед
      digitalWrite(MOTOR_DIR_L, HIGH);
      digitalWrite(MOTOR_DIR_R, HIGH);
      break;
    case 2: // Назад
      digitalWrite(MOTOR_DIR_L, LOW);
      digitalWrite(MOTOR_DIR_R, LOW);
      break;
    case 3: // Влево
      digitalWrite(MOTOR_DIR_L, LOW);
      digitalWrite(MOTOR_DIR_R, HIGH);
      break;
    case 4: // Вправо
      digitalWrite(MOTOR_DIR_L, HIGH);
      digitalWrite(MOTOR_DIR_R, LOW);
      break;
    case 5: // Стоп
      stopMove();
      isMoving = false;
      return;
    default:
      stopMove();
      isMoving = false;
      return;
  }
  
  // Устанавливаем скорость
  analogWrite(MOTOR_POW_L, cmd.speed);
  analogWrite(MOTOR_POW_R, cmd.speed);
}

void stopMove() {
  digitalWrite(MOTOR_DIR_L, LOW);
  digitalWrite(MOTOR_DIR_R, LOW);
  analogWrite(MOTOR_POW_L, 0);
  analogWrite(MOTOR_POW_R, 0);
}

// void printCommand(Command cmd) {
//   const char* dirNames[] = {"", "ВПЕРЕД", "НАЗАД", "ВЛЕВО", "ВПРАВО", "СТОП"};
//   Serial.print(dirNames[cmd.direction]);
//   Serial.print(", скорость=");
//   Serial.print(cmd.speed);
//   Serial.print(", время=");
//   Serial.print(cmd.duration / 10.0);
//   Serial.println(" сек");
// }

void loop() {
  // Обрабатываем очередь команд
  processQueue();
  
  // Индикация работы
  static unsigned long lastBlink = 0;
  unsigned long currentTime = millis();
  
  if (isMoving) {
    // Быстро мигаем когда движемся (каждые 200 мс)
    if (currentTime - lastBlink > 200) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      lastBlink = currentTime;
    }
  } else {
    // Медленно мигаем когда стоим (каждые 1000 мс)
    if (currentTime - lastBlink > 1000) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      lastBlink = currentTime;
    }
  }
  
  // // Логирование каждые 5 секунд (для отладки)
  // if (currentTime - lastProcessingTime > 5000) {
  //   lastProcessingTime = currentTime;
  //   Serial.print("Состояние: ");
  //   Serial.print(isMoving ? "ДВИЖЕНИЕ" : "ОЖИДАНИЕ");
  //   Serial.print(", команд в очереди: ");
  //   Serial.println(queueCount);
  // }
  
  // Небольшая задержка для стабильности
  delay(10);
}
// #include <Wire.h>

// #define MOTOR_DIR_L 7 //Пин контроля направления левого мотора
// #define MOTOR_DIR_R 4 //Пин контроля направления правого мотора

// #define MOTOR_POW_L 6 //Пин для контроля мощности левого мотора
// #define MOTOR_POW_R 5 //Пин для контроля мощности правого мотора

// void setup() {
//   //Общение с rasberry PI (I2C)
//   Wire.begin(0x8);
//   Wire.onReceive(receiveEvent);

//   Serial.begin(9600);

//   //Настройка двигателей
//   pinMode(MOTOR_DIR_L, OUTPUT);
//   pinMode(MOTOR_DIR_R, OUTPUT);
//   pinMode(MOTOR_POW_L, OUTPUT);
//   pinMode(MOTOR_POW_R, OUTPUT);

//   // Лампочка
//   pinMode(LED_BUILTIN, OUTPUT);
// }

// void receiveEvent(int numByte) {
//   if (numByte >= 3) { // Ждем минимум 3 байта (команда, скорость, время)
//     int command = Wire.read(); // Первый байт — это 'cmd' из write_i2c_block_data
//     int speed = Wire.read();   // Второй байт
//     int duration = Wire.read(); // Третий байт

//     Serial.print("Command: ");
//     Serial.println(command);
//     Serial.print("Speed: ");
//     Serial.println(speed);
//     Serial.print("Duration: ");
//     Serial.println(duration);

//     executeMove(command, speed, duration);
//   }
// }

// void executeMove(int cmd, int speed, int time) {
//   switch (cmd) {
//     case 1: //Вперед
//       digitalWrite(MOTOR_DIR_L, HIGH);
//       digitalWrite(MOTOR_DIR_R, HIGH);
//       analogWrite(MOTOR_POW_L, speed);
//       analogWrite(MOTOR_POW_R, speed);
      
//       delay(time * 1000); // Секунды в миллисекунды
      
//       stopMove(); // Останавливаемся
//       break;

//     case 2: //Назад
//       digitalWrite(MOTOR_DIR_L, LOW);
//       digitalWrite(MOTOR_DIR_R, LOW);
//       analogWrite(MOTOR_POW_L, speed);
//       analogWrite(MOTOR_POW_R, speed);
      
//       delay(time * 1000); // Секунды в миллисекунды
      
//       stopMove(); // Останавливаемся
//       break;

//     case 3: //Влево
//       digitalWrite(MOTOR_DIR_L, LOW);
//       digitalWrite(MOTOR_DIR_R, HIGH);
//       analogWrite(MOTOR_POW_L, speed);
//       analogWrite(MOTOR_POW_R, speed);
      
//       delay(time * 1000); // Секунды в миллисекунды
      
//       stopMove(); // Останавливаемся
//       break;

//     case 4: //Вправо
//       digitalWrite(MOTOR_DIR_L, HIGH);
//       digitalWrite(MOTOR_DIR_R, LOW);
//       analogWrite(MOTOR_POW_L, speed);
//       analogWrite(MOTOR_POW_R, speed);
      
//       delay(time * 1000); // Секунды в миллисекунды
      
//       stopMove(); // Останавливаемся
//       break;

//     case 5: //Стоп
//       stopMove();
//       break;
    
//     default:
//       stopMove();
//       break;
//   }
// }

// void stopMove() {
//     digitalWrite(MOTOR_DIR_L, LOW);
//     digitalWrite(MOTOR_DIR_R, LOW);
//     analogWrite(MOTOR_POW_L, 0);
//     analogWrite(MOTOR_POW_R, 0);
// }

// void loop() {
//   digitalWrite(LED_BUILTIN, HIGH);
//   delay(1000);                     
//   digitalWrite(LED_BUILTIN, LOW);  
//   delay(1000);    
// }
