# Keep Tasmota's __DATE__ and __TIME__ stable across rebuilds (upstream v16.1.0).
Import("env")
env["ENV"]["SOURCE_DATE_EPOCH"] = "1797520765"
env["ENV"]["TZ"] = "UTC"
