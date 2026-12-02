import subprocess
import os
import json
from fastapi import FastAPI
from fastapi.responses import JSONResponse, FileResponse

app = FastAPI()

CPP_APP = "../build/recommendation_app"

@app.get("/")
def index():
    return FileResponse("static/index.html")

@app.get("/api/recommendations")
def recommendations(lat="", lon="", city="", radius="", description=""):
    cmd = [CPP_APP]
    if lat: cmd += ["--lat", lat]
    if lon: cmd += ["--lon", lon]
    if city: cmd += ["--city", city]
    if radius: cmd += ["--radius", radius]
    if description:
        cmd += ["--description"]

    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        if result.returncode != 0:
            return JSONResponse({"error": result.stderr.strip()}, status_code=500)
        return JSONResponse(json.loads(result.stdout))
    except subprocess.TimeoutExpired:
        return JSONResponse({"error": "Превышено время ожидания"}, status_code=504)
    except Exception as e:
        return JSONResponse({"error": str(e)}, status_code=500)