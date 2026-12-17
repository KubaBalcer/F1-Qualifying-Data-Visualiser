#this file will be to handle data from fastf1 which is made for python so will translate it into CSV files so we can use it for C++
import os
import sys
import fastf1

year = int(sys.argv[1])
Track = sys.argv[2]
Drivers = [sys.argv[3],sys.argv[4]]

os.makedirs("Cache", exist_ok=True)# loading up a file for all of fast f1, exist_ok is used to make sure the session doesnt crash if it already exists
fastf1.Cache.enable_cache("Cache")

session = fastf1.get_session(year,Track,"Q")# loads up the specific data we want
session.load(laps=True, telemetry=True, weather=False, messages=False)# dont enable weather and messages as we dont need them and this will only slow us down

for Driver in Drivers:
    lap = session.laps.pick_drivers(Driver).pick_fastest()
    tel = lap.get_telemetry().add_distance()
    out = tel[["Time","X","Y","Speed","Distance"]].copy()
    out["Time"] = out["Time"].dt.total_seconds()#laptime achieved
    out.to_csv(f"{Driver}.csv", index=False)# table of driver's data
    print(Driver, lap["LapTime"],len("Out"),"rows")