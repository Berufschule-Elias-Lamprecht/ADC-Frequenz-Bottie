#include <avr/io.h>
#include <avr/interrupt.h>

uint16_t read_ADC(void);

void config_ADC(void)
{
	ADCSRA |= (1 << ADEN);			// ADCRSA & B sind die Config Register und ADEN ist der Aktivierungs Pin.
	ADMUX |= (1 << REFS0);			// ADMUX Register kontrolliert refrenz spannungen (max spannung aka 1023). REFS0 ist 5v.
	ADCSRA |= (1 << ADPS0) | (1 << ADPS1) | (1 << ADPS2); // ADPS2:0 sind die Prescaler pins im Config Register.
	ADMUX |= (1 << MUX0);			// Kanal 1 -> Pin PF1 aktivieren (kann nur einer gleichzeitig sein.) (MUX2:0 <- 25.1)
	(void) read_ADC();				// lesen und wegwerfen. da die erste Lesung falsch sein wird.
}

void config_PWM_Timer(void)
{
	DDRB |= (1 << PB5); // OC1A als Ausgang setzen.

	TCCR1A |= (1 << WGM11);
	TCCR1B |= (1 << WGM12) | (1 << WGM13); // FAST PWM Mode, mode 14 auf dem timer. (Timer1)

	ICR1 = 62500; // PWM Frequenz festlegen.
	OCR1A = 31250; // DutycycleA auf 50% einstellen (gibt 3 aka 3 können gleichzeitig mit 3 verschiedenen Werten laufen.)

	TCCR1A |= (1 << COM1A1); // Ausgang für PWM konfigurieren (non inverting mode (Table 17-4))

	TIMSK1 |= (1 << OCIE1A); // Compare Match A Interrupt aktivieren.

	TCCR1B |= (1 << CS12); // Prescaler 256 setzen und damit Timer1 starten. (Table 17-6).
}

uint16_t read_ADC(void)
{
	ADCSRA |= (1 << ADSC); // Messung starten im Config Register.

	while(ADCSRA & (1 << ADSC)) {} // Warten bis Controller fertig mit messen is (controller setzt es automatisch wieder auf 0 wenn fertig).

	return ADC; // ADC zurückgeben.
}

int main(void)
{
	config_ADC();			// ADC configen.
	config_PWM_Timer();		// timer configen.

	sei();					// Interrupts global aktivieren.

	while (1)
	{
	}
}

ISR(TIMER1_COMPA_vect)
{
	uint16_t adcValue = read_ADC(); // ADC wert holen.

	uint16_t icr1Value = ((61875 / 1023) * adcValue + 625 - 1); // Max_Wert / Max_ADC_Wert * adc_Wert + missing_625_zum_max - minus_1_für_ICR_wert.

	ICR1 = icr1Value;	    // ICR wert setzen.
	OCR1A = icr1Value / 2; // OCR1A auf die hälfte von icr1 setzen.
}