from astropy.time import Time
import astropy.units as u

j2000 = Time("2000-01-01 11:58:55.816", scale="utc")
print(j2000.unix * 1e6)
