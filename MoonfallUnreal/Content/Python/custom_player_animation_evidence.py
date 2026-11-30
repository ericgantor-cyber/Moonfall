"""Shared pure validation of Blender animation deformation evidence."""
import math

def require_animated_body(evidence, label):
    metrics = evidence.get("animated_body")
    if not isinstance(metrics, dict):
        raise RuntimeError("Missing animated-body verification: " + label)
    def finite(key):
        value = metrics.get(key)
        if type(value) not in (int, float) or not math.isfinite(value):
            raise RuntimeError("Invalid animated-body metric: " + label + "/" + key)
        return value
    if (metrics.get("frames_sampled") != 5
            or metrics.get("triangle_samples") != 37360
            or not 0.2 <= finite("min_area_ratio") <= finite("max_area_ratio") <= 5.0
            or not 0.0 < finite("min_normal_cosine") <= 1.000001
            or finite("min_full_growth_rms_m") <= 0.0001):
        raise RuntimeError("Animated-body verification rejected: " + label)
