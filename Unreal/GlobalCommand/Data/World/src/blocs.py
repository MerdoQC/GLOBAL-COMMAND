NATO='US GB FR DE IT CA ES TR GR NL PL BE PT NO DK IS LU CZ HU RO BG SK SI HR EE LV LT AL MK ME FI SE'.split()
EU='DE FR IT ES GR NL PL BE PT DK LU CZ HU RO BG SK SI HR EE LV LT IE AT SE FI MT CY'.split()
ASEAN='ID MY SG TH PH VN MM KH LA BN'.split()
ARAB='SA AE QA KW BH OM JO IQ LB SY EG LY TN DZ MA SD SO DJ KM MR YE PS'.split()
GCC='SA AE QA KW BH OM'.split()
AFR='DZ AO BJ BW BF BI CM CV CF TD KM CG CD CI DJ EG GQ ER SZ ET GA GM GH GN GW KE LS LR LY MG MW ML MR MU MA MZ NA NE NG RW ST SN SC SL SO ZA SS SD TZ TG TN UG ZM ZW'.split()
CSTO='RU BY KZ KG TJ AM'.split()
BRICS='BR RU IN CN ZA EG ET IR AE ID'.split()
MERC='AR BR PY UY BO'.split()
EAST=set('RU CN IR KP BY SY VE CU NI'.split())
WEST=set(NATO+['JP','KR','AU','NZ','IL','IE','AT','CH','TW','UA'])
RIVAL=[('RU','UA',-90),('IL','IR',-90),('US','IR',-80),('IN','PK',-70),('KP','KR',-85),('KP','US',-70),('KP','JP',-60),('CN','TW',-80),('CN','JP',-30),('US','CN',-30),('US','RU',-10),
('CN','IN',-30),('TR','GR',-25),('TR','IL',-30),('SA','IR',-35),('AM','AZ',-80),('TR','AM',-25),('TR','AZ',40),('TR','PK',30),('CN','PK',30),('RU','IR',20),('RU','CN',25),('RU','IN',15),
('IL','EG',5),('IL','AE',12),('IL','JO',3),('IL','SA',-5),('IL','LB',-70),('IL','SY',-70),('IL','PS',-60),('IL','YE',-60),('KR','JP',5),('ET','ER',-30),('ET','EG',-30),('MA','DZ',-40),('RW','CD',-50),('SD','SS',-30),
('VE','US',-50),('CU','US',-50),('IN','CN',-30),('CY','TR',-35),('RS','XK',-60),('GE','RU',-45),('AF','PK',-30),('IQ','IR',10),('QA','SA',10),('SA','YE',-15),('RU','TR',-8),('FR','DZ',-10),('FR','ML',-30),('IN','BD',5),('CN','PH',-35),('CN','VN',-20),('SA','AE',30),('EG','SA',20),('GR','IL',20),('GR','EG',15),('TR','LY',15),('TR','QA',30),('UA','PL',8),('UA','TR',10)]
