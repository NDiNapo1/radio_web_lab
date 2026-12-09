#! /usr/bin/python3
import cgi, cgitb
import sys
import subprocess

RADIO_TUNER_FAKE_ADC_PINC_OFFSET = 0
RADIO_TUNER_TUNER_PINC_OFFSET    = 1
RADIO_ENABLE_REG_OFFSET          = 2
RADIO_PERIPH_ADDRESS = 0x43c00000

CLOCK_HZ = 125e6
PHASE_BITS = 27

def devmem_write(offset, value):
  addr = RADIO_PERIPH_ADDRESS + 4 * offset
  subprocess.run(["devmem", hex(addr), "w", hex(value & 0xFFFFFFFF)], check=True)

def freq_to_pinc(freq_hz):
  return int(round(freq_hz * (1 << PHASE_BITS) / CLOCK_HZ))
  
# Create instance of FieldStorage
form = cgi.FieldStorage()

# Get data from fields
adc_freq_hz  = int(form.getvalue('adc_freq_hz'))
tune_freq_hz  = int(form.getvalue('tune_freq_hz'))
streaming = form.getvalue('streaming')


# Send the result to the browser
print ("Content-type:text/html")
print()
print ("<html>")
print ('<head>')
print ("<title>Radio Configurator</title>")
print ('</head>')
print ('<body>')
print ("<h2>Radio Configurator</h2>")
print ("Setting up the radio now...<br>")

# Calculate and set the Fake ADC and Tuner PINCs
pinc_adc   = freq_to_pinc(adc_freq_hz)
pinc_tuner = freq_to_pinc(tune_freq_hz)
devmem_write(RADIO_TUNER_FAKE_ADC_PINC_OFFSET, pinc_adc)
devmem_write(RADIO_TUNER_TUNER_PINC_OFFSET, pinc_tuner)

print ("ADC Freq = %d, Tune Freq = %d<br>" %(adc_freq_hz,tune_freq_hz))
if (streaming == "streaming"):
    devmem_write(RADIO_ENABLE_REG_OFFSET, 1)
    print ("Streaming is Enabled<br>")
else :
    devmem_write(RADIO_ENABLE_REG_OFFSET, 0)
    print ("Streaming is Disabled<br>")
print ('</body>')
print ('</html>')

