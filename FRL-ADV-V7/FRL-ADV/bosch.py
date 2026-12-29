"""Extract only Bosch's 328-byte configuration and its redistribution notice."""
from pathlib import Path
import re,urllib.request

root=Path(__file__).resolve().parent
rev='41129fcfe39c583ee5462d79195741945d51c1fe'
url=f'https://raw.githubusercontent.com/boschsensortec/BMI270_SensorAPI/{rev}/bmi270_maximum_fifo.c'
raw=urllib.request.urlopen(url,timeout=25).read().decode('utf8')
notice=raw[:raw.index('* @file')].strip()+'\n*/\n'
config=re.search(r'const uint8_t bmi270_maximum_fifo_config_file\[\] = \{(.*?)\};',raw,re.S)[1]
blob=bytes(int(v,16) for v in re.findall('0x[0-9a-f]{2}',config))
assert len(blob)==328 and 'BSD-3-Clause' in notice
(root/'BMI270.txt').write_text(url+'\n'+notice,encoding='ascii')
(root/'bmi_config.h').write_text(notice+'static const uint8_t bmiConfig[]={'+config+'};\n',encoding='ascii')
