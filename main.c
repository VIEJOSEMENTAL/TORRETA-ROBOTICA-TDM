
/*
  TORRETA DIDACTICA DE DOS EJES
  PIC18F4550 - 20 MHz
  MPLAB XC8
  Proteus 8

  Servo X: RC2
  Servo Y: RC1
  HC-SR04: TRIG RA0, ECHO RA1
  Boton: RB2, activo en LOW
  Servo Z: RC0

  LCD: RD0, RD1, RD4, RD5, RD6, RD7
*/

#include <xc.h>
#include "lcd.h"

#pragma config PLLDIV = 1
#pragma config CPUDIV = OSC1_PLL2
#pragma config USBDIV = 1
#pragma config FOSC = HS
#pragma config FCMEN = OFF
#pragma config IESO = OFF
#pragma config PWRT = OFF
#pragma config BOR = ON
#pragma config BORV = 3
#pragma config VREGEN = OFF
#pragma config WDT = OFF
#pragma config WDTPS = 32768
#pragma config CCP2MX = ON
#pragma config PBADEN = ON
#pragma config LPT1OSC = OFF
#pragma config MCLRE = ON
#pragma config STVREN = ON
#pragma config LVP = OFF
#pragma config ICPRT = OFF
#pragma config XINST = OFF
#pragma config DEBUG = OFF
#pragma config CP0 = OFF
#pragma config CP1 = OFF
#pragma config CP2 = OFF
#pragma config CP3 = OFF
#pragma config CPB = OFF
#pragma config CPD = OFF
#pragma config WRT0 = OFF
#pragma config WRT1 = OFF
#pragma config WRT2 = OFF
#pragma config WRT3 = OFF
#pragma config WRTC = OFF
#pragma config WRTB = OFF
#pragma config WRTD = OFF
#pragma config EBTR0 = OFF
#pragma config EBTR1 = OFF
#pragma config EBTR2 = OFF
#pragma config EBTR3 = OFF
#pragma config EBTRB = OFF

#define _XTAL_FREQ 20000000UL
#define Delay_us(x) __delay_us(x)
#define Delay_ms(x) __delay_ms(x)
static char *Numero(unsigned int valor, char *texto) {
    char *cursor = texto + 6;
    *cursor = '\0';
    do {
        *--cursor = (char)('0' + valor % 10);
        valor /= 10;
    } while (valor);
    return cursor;
}

// VARIABLES
unsigned short angX = 90;
unsigned short angY = 90;
unsigned short dirX = 1;
unsigned short dirY = 1;

unsigned short angZ = 0;
unsigned short sentidoZ = 0;
unsigned char pausaZ = 0;
unsigned short botonMuestra = 1;
unsigned short botonEstable = 1;

unsigned short contadorBarrido = 0;
unsigned short contadorMedicion = 0;

unsigned int distancia = 0;
unsigned int ticks;
unsigned long espera;
unsigned long tiempoUS;

char texto[7];

// MEDICION DE DISTANCIA
unsigned int MedirDistancia() {

    LATAbits.LATA0 = 0;
    Delay_us(5);
    LATAbits.LATA0 = 1;
    Delay_us(10);
    LATAbits.LATA0 = 0;

    espera = 0;

    while(PORTAbits.RA1 == 0) {
        Delay_us(10);
        espera++;

        if(espera >= 3000) {
            return 0;
        }
    }

    T1CON = 0x00;
    TMR1H = 0;
    TMR1L = 0;

    // Timer1 interno, prescaler 1:2
    T1CON = 0x91;

    while(PORTAbits.RA1 == 1) {
        ticks = ((unsigned int)TMR1H << 8) | TMR1L;

        if(ticks >= 60000) {
            T1CON = 0;
            return 0;
        }
    }

    T1CON = 0;

    ticks = ((unsigned int)TMR1H << 8) | TMR1L;

    // 20 MHz, prescaler 1:2:
    // 1 tick = 0.4 microsegundos
    tiempoUS = ((unsigned long)ticks * 2) / 5;

    return (unsigned int)(tiempoUS / 58);
}


volatile unsigned short anchoX = 30, anchoY = 30, anchoZ = 30;
volatile unsigned short tramaLista = 0;
volatile unsigned short anchoPendienteX = 30, anchoPendienteY = 30, anchoPendienteZ = 30;
unsigned int fasePWM = 399;

// Timer2 interrumpe cada 50 us a 20 MHz. 400 pasos forman 20 ms.
void __interrupt() servo_isr(void) {
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        fasePWM++;
        if (fasePWM == 400) {
            fasePWM = 0;
            anchoX = anchoPendienteX;
            anchoY = anchoPendienteY;
            anchoZ = anchoPendienteZ;
            LATC |= 0x07;
            tramaLista = 1;
        } else {
            if (fasePWM == anchoX) LATCbits.LATC2 = 0;
            if (fasePWM == anchoY) LATCbits.LATC1 = 0;
            if (fasePWM == anchoZ) {
                __delay_us(1);
                LATCbits.LATC0 = 0;
            }
        }
    }
}

void ActualizarServos() {
    unsigned short x, y, z;
    x = 20 + ((unsigned int)angX + 4) / 9;
    y = 20 + ((unsigned int)angY + 4) / 9;
    z = 30 + angZ / 9;

    // El ISR copia los valores pendientes al comienzo de la siguiente trama.
    INTCONbits.GIE = 0;
    anchoPendienteX = x;
    anchoPendienteY = y;
    anchoPendienteZ = z;
    INTCONbits.GIE = 1;
}

void ActualizarBoton() {
    unsigned short lectura;
    lectura = PORTBbits.RB2;
    if (lectura != botonMuestra) {
        botonMuestra = lectura;
    } else if (lectura != botonEstable) {
        botonEstable = lectura;
        if (!lectura && sentidoZ == 0) sentidoZ = 1;
    }

    if (sentidoZ == 1) {
        angZ += 9;
        if (angZ == 90) {
            sentidoZ = 2;
            pausaZ = 110;  // 2.2 s de simulacion en 90 grados.
        }
    } else if (pausaZ != 0) {
        pausaZ--;
    } else if (sentidoZ == 2) {
        angZ -= 9;
        if (angZ == 0) sentidoZ = 0;
    }
}

// BARRIDO AUTOMATICO
void MoverBarrido() {

    if(dirX == 1) {
        if(angX < 150) angX += 5;
        else dirX = 0;
    }
    else {
        if(angX > 30) angX -= 5;
        else dirX = 1;
    }

    if(dirY == 1) {
        if(angY < 120) angY += 5;
        else dirY = 0;
    }
    else {
        if(angY > 60) angY -= 5;
        else dirY = 1;
    }
}

// MOSTRAR DATOS EN LCD
void MostrarLCD() {

    Lcd_Out(1,1,"DIST:           ");
    Lcd_Out(2,1,"X:     Y:       ");

    if(distancia == 0) {
        Lcd_Out(1,7,"SIN ECO");
    }
    else {
        Lcd_Out(1,7,Numero(distancia,texto));
        Lcd_Out(1,13,"cm");
    }

    Lcd_Out(2,3,Numero(angX,texto));

    Lcd_Out(2,10,Numero(angY,texto));
}

// PROGRAMA PRINCIPAL
void main() {

    ADCON1 = 0x0F;
    CMCON = 0x07;

    TRISA = 0x02;
    TRISB = 0xFF;
    TRISC = 0x00;
    TRISD = 0x00;

    LATA = 0;
    LATC = 0;
    LATD = 0;

    Lcd_Init();
    Lcd_Cmd(LCD_CLEAR);
    Lcd_Cmd(LCD_CURSOR_OFF);

    Lcd_Out(1,1,"TORRETA ROBOTICA");
    Lcd_Out(2,1,"INICIANDO...");

    Delay_ms(1200);
    Lcd_Cmd(LCD_CLEAR);

    botonMuestra = PORTBbits.RB2;
    botonEstable = botonMuestra;

    RCONbits.IPEN = 0;
    PR2 = 249;
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    T2CON = 0x04;

    while(1) {
        while (!tramaLista) {}
        tramaLista = 0;
        ActualizarBoton();

        // ACTUALIZAR BARRIDO
        contadorBarrido++;

        if(contadorBarrido >= 4) {
            contadorBarrido = 0;
            MoverBarrido();
        }

        ActualizarServos();

        // MEDIR Y MOSTRAR DISTANCIA
        contadorMedicion++;

        if(contadorMedicion >= 5) {
            contadorMedicion = 0;

            distancia = MedirDistancia();
            MostrarLCD();
        }
    }
}

