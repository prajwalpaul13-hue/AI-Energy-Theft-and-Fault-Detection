
import pandas as pd
import joblib

from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import train_test_split
from sklearn.metrics import accuracy_score, classification_report

DATA_FILE = "DATASET/dataset.csv"
MODEL_FILE = "model.joblib"

FEATURES = [
    "supply_voltage",
    "supply_current",
    "supply_power",
    "load_voltage",
    "load_current",
    "load_power",
    "current_difference"
]

LABELS = {
    0: "NORMAL",
    1: "THEFT",
    2: "FAULT"
}

# Load genuine labelled data
df = pd.read_csv(DATA_FILE)

df["actual_label"] = pd.to_numeric(
    df["actual_label"], errors="coerce"
)

df = df.dropna(subset=FEATURES + ["actual_label"])

df["actual_label"] = df["actual_label"].astype(int)

if not set(df["actual_label"].unique()).issubset(LABELS):
    raise ValueError("Labels must be 0, 1 or 2.")

counts = df["actual_label"].value_counts()

print("Samples per class:")
print(counts)

if len(counts) != 3 or counts.min() < 5:
    raise ValueError(
        "Need at least 5 genuine labelled samples "
        "for EACH class: 0, 1 and 2."
    )

X = df[FEATURES]
y = df["actual_label"]

X_train, X_test, y_train, y_test = train_test_split(
    X,
    y,
    test_size=0.20,
    random_state=42,
    stratify=y
)

model = RandomForestClassifier(
    n_estimators=300,
    class_weight="balanced",
    min_samples_leaf=2,
    random_state=42
)

model.fit(X_train, y_train)

predictions = model.predict(X_test)

accuracy = accuracy_score(y_test, predictions)

print("\nModel evaluation")
print("----------------")
print("Test accuracy:", round(accuracy * 100, 2), "%")

print(classification_report(
    y_test,
    predictions,
    labels=[0, 1, 2],
    target_names=["NORMAL", "THEFT", "FAULT"],
    zero_division=0
))

joblib.dump(
    {
        "model": model,
        "features": FEATURES,
        "labels": LABELS
    },
    MODEL_FILE
)

print("\nModel saved as:", MODEL_FILE)
