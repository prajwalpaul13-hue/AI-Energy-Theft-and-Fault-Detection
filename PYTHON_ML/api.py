
from flask import Flask, request, jsonify
import joblib
import pandas as pd
import os

app = Flask(__name__)

MODEL_FILE = "model.joblib"

bundle = None

if os.path.exists(MODEL_FILE):
    bundle = joblib.load(MODEL_FILE)
    print("ML model loaded successfully.")
else:
    print("Model not trained yet.")

@app.route("/health", methods=["GET"])
def health():
    return jsonify({
        "server": "running",
        "model_loaded": bundle is not None
    })

@app.route("/predict", methods=["POST"])
def predict():

    if bundle is None:
        return jsonify({
            "error": "Model not trained yet"
        }), 503

    data = request.get_json(silent=True)

    if not isinstance(data, dict):
        return jsonify({"error": "Invalid JSON"}), 400

    features = bundle["features"]

    try:
        values = {
            feature: float(data[feature])
            for feature in features
        }
    except (KeyError, TypeError, ValueError):
        return jsonify({
            "error": "Missing or invalid sensor readings"
        }), 400

    if any(not pd.notna(v) for v in values.values()):
        return jsonify({"error": "Invalid sensor values"}), 400

    X = pd.DataFrame([values], columns=features)

    model = bundle["model"]
    prediction = int(model.predict(X)[0])

    label = bundle["labels"][prediction]

    return jsonify({
        "status_code": prediction,
        "status": label
    })

if __name__ == "__main__":
    app.run(
        host="0.0.0.0",
        port=5000,
        debug=False
    )
