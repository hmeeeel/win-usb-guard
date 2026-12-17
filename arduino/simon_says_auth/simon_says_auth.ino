/*
  Аутентификация через "Саймон говорит" с ШИМ эффектами
  
  Протокол:
  - Ждёт команду "START\n" по Serial
  - Запускает игру (5 элементов)
  - Таймаут 60 секунд на всю игру
  - Отправляет "WIN\n" или "FAIL\n"
  
  Аппаратная часть:
  - Кнопки: пины 2, 3, 4, 5 (INPUT_PULLUP)
  - Светодиоды (PWM): пины 6, 9, 10, 11
*/

const byte NUM_LEDS = 4;
const byte ledPins[NUM_LEDS] = {6, 9, 10, 11};  // ШИМ-совместимые пины
const byte btnPins[NUM_LEDS] = {2, 3, 4, 5};
const unsigned long TOTAL_GAME_TIMEOUT_MS = 60000; 
const byte SEQUENCE_LENGTH = 5;
byte sequence[SEQUENCE_LENGTH];

// Тайминги
const unsigned int STEP_ON_TIME = 500;
const unsigned int STEP_OFF_TIME = 200;

// Параметры ШИМ
const byte PWM_MAX = 255;        // Максимальная яркость
const byte PWM_MIN = 0;          // Минимальная яркость
const byte FADE_STEP = 15;       // Шаг затухания/нарастания
const byte FADE_DELAY = 10;      // Задержка между шагами (мс)

// Анимации
const byte WIN_BLINKS = 3;
const unsigned int WIN_BLINK_DELAY = 200;
const byte FAIL_BLINKS = 10;
const unsigned int FAIL_BLINK_DELAY = 80;

// Состояния
enum GameState {
    STATE_IDLE,           // Ожидание команды START
    STATE_SHOW_SEQUENCE,  // Показ последовательности
    STATE_USER_INPUT,     // Ожидание ввода пользователя
    STATE_WIN,            // Победа
    STATE_FAIL            // Проигрыш
};

GameState currentState = STATE_IDLE;
String inputBuffer = "";

void setup() {
    Serial.begin(9600);
    
    for (byte i = 0; i < NUM_LEDS; i++) {
        pinMode(ledPins[i], OUTPUT);
        analogWrite(ledPins[i], PWM_MIN);
        pinMode(btnPins[i], INPUT_PULLUP);
    }
    
    randomSeed(analogRead(A0));
    
    // Индикация готовности
    readyIndicator();
    
    Serial.println("READY");
}

void loop() {
    // Чтение команд из Serial
    while (Serial.available() > 0) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (inputBuffer.length() > 0) {
                processCommand(inputBuffer);
                inputBuffer = "";
            }
        } else {
            inputBuffer += c;
        }
    }
}

void processCommand(String cmd) {
    cmd.trim();
    cmd.toUpperCase();
    
    if (cmd == "START") {
        playGame();
    } else if (cmd == "PING") {
        Serial.println("PONG");
    } else if (cmd == "STATUS") {
        Serial.println("IDLE");
    }
}

void playGame() {
    currentState = STATE_SHOW_SEQUENCE;
    
    // Генерируем новую последовательность
    generateSequence();
    
    // Небольшая пауза перед началом
    delay(500);
    
    // Показываем последовательность
    showSequence();
    
    currentState = STATE_USER_INPUT;
    
    // Получаем ввод пользователя с таймаутом
    bool success = getUserInput();
    
    if (success) {
        currentState = STATE_WIN;
        winAnimation();
        Serial.println("WIN");
    } else {
        currentState = STATE_FAIL;
        failAnimation();
        Serial.println("FAIL");
    }
    
    currentState = STATE_IDLE;
}

void generateSequence() {
    for (byte i = 0; i < SEQUENCE_LENGTH; i++) {
        sequence[i] = random(0, NUM_LEDS);
    }
}

void showSequence() {
    delay(400);
    
    for (byte i = 0; i < SEQUENCE_LENGTH; i++) {
        byte led = sequence[i];
        
        // Плавное включение
        fadeIn(led);
        delay(STEP_ON_TIME - (FADE_STEP * FADE_DELAY * 2));
        // Плавное выключение
        fadeOut(led);
        
        delay(STEP_OFF_TIME);
    }
}

bool getUserInput() {
    unsigned long gameStartTime = millis();
    
    for (byte i = 0; i < SEQUENCE_LENGTH; i++) {
        // Вычисляем оставшееся время
        unsigned long elapsedTime = millis() - gameStartTime;
        
        if (elapsedTime >= TOTAL_GAME_TIMEOUT_MS) {
            Serial.println("TIMEOUT");
            timeoutIndicator();
            return false;
        }
        
        unsigned long remainingTime = TOTAL_GAME_TIMEOUT_MS - elapsedTime;
        
        // Ждём нажатия с оставшимся временем
        int pressedButton = waitForButtonPressWithTimeout(remainingTime);
        
        if (pressedButton < 0) {
            return false;
        }
        
        // Быстрая вспышка при нажатии
        analogWrite(ledPins[pressedButton], PWM_MAX);
        delay(200);
        analogWrite(ledPins[pressedButton], PWM_MIN);
        
        if (pressedButton != sequence[i]) {
            return false;
        }
        
        delay(100);
    }
    
    return true;
}

int waitForButtonPressWithTimeout(unsigned long timeoutMs) {
    unsigned long startTime = millis();
    
    // Ждём отпускания всех кнопок
    while (!allButtonsReleased()) {
        if (millis() - startTime > timeoutMs) {
            return -1;
        }
        delay(10);
    }
    
    startTime = millis();
    
    // Ждём нажатия кнопки
    while (true) {
        if (millis() - startTime > timeoutMs) {
            timeoutIndicator();
            return -1;
        }
        
        for (byte i = 0; i < NUM_LEDS; i++) {
            if (digitalRead(btnPins[i]) == LOW) {
                delay(30);  // Дебаунс
                if (digitalRead(btnPins[i]) == LOW) {
                    // Ждём отпускания
                    while (digitalRead(btnPins[i]) == LOW) {
                        delay(10);
                    }
                    delay(30);
                    return i;
                }
            }
        }
        
        delay(10);
    }
}

bool allButtonsReleased() {
    for (byte i = 0; i < NUM_LEDS; i++) {
        if (digitalRead(btnPins[i]) == LOW) {
            return false;
        }
    }
    return true;
}

// ===== ШИМ ФУНКЦИИ =====

void fadeIn(byte ledIndex) {
    for (int brightness = PWM_MIN; brightness <= PWM_MAX; brightness += FADE_STEP) {
        analogWrite(ledPins[ledIndex], brightness);
        delay(FADE_DELAY);
    }
    analogWrite(ledPins[ledIndex], PWM_MAX);
}

void fadeOut(byte ledIndex) {
    for (int brightness = PWM_MAX; brightness >= PWM_MIN; brightness -= FADE_STEP) {
        analogWrite(ledPins[ledIndex], brightness);
        delay(FADE_DELAY);
    }
    analogWrite(ledPins[ledIndex], PWM_MIN);
}

void fadeInAll() {
    for (int brightness = PWM_MIN; brightness <= PWM_MAX; brightness += FADE_STEP) {
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], brightness);
        }
        delay(FADE_DELAY);
    }
}

void fadeOutAll() {
    for (int brightness = PWM_MAX; brightness >= PWM_MIN; brightness -= FADE_STEP) {
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], brightness);
        }
        delay(FADE_DELAY);
    }
}

void pulseLed(byte ledIndex, byte pulses) {
    for (byte k = 0; k < pulses; k++) {
        fadeIn(ledIndex);
        fadeOut(ledIndex);
    }
}

// ===== ИНДИКАТОРЫ И АНИМАЦИИ =====

void readyIndicator() {
    // Плавное включение и выключение всех LED
    fadeInAll();
    delay(200);
    fadeOutAll();
}

void timeoutIndicator() {
    // Волновой эффект для таймаута
    for (byte k = 0; k < 3; k++) {
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], PWM_MAX);
            delay(50);
        }
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], PWM_MIN);
            delay(50);
        }
    }
}

void winAnimation() {
    // Красивое мигание с плавным затуханием
    for (byte k = 0; k < WIN_BLINKS; k++) {
        fadeInAll();
        delay(WIN_BLINK_DELAY / 2);
        fadeOutAll();
        delay(WIN_BLINK_DELAY / 2);
    }
}

void failAnimation() {
    // Быстрое агрессивное мигание
    for (byte k = 0; k < FAIL_BLINKS; k++) {
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], PWM_MAX);
        }
        delay(FAIL_BLINK_DELAY);
        for (byte i = 0; i < NUM_LEDS; i++) {
            analogWrite(ledPins[i], PWM_MIN);
        }
        delay(FAIL_BLINK_DELAY);
    }
}
