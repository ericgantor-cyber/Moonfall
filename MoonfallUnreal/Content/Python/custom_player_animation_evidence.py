"""Shared pure validation of Blender animation deformation evidence."""
import math

def require_animated_body(evidence, label):
    if not isinstance(evidence, dict):
        raise RuntimeError("Missing animation evidence: " + label)
    metrics = evidence.get("animated_body")
    if not isinstance(metrics, dict):
        raise RuntimeError("Missing animated-body verification: " + label)
    def finite(key, record=metrics):
        value = record.get(key)
        if type(value) not in (int, float) or not math.isfinite(value):
            raise RuntimeError("Invalid animation metric: " + label + "/" + key)
        return value
    durations = {"Idle":48,"Walk":24,"Run":18,"Fall":24,"Swim":30}
    if (label not in durations or type(evidence.get("frames")) is not int
            or evidence["frames"] != durations[label]
            or finite("pose_motion_m", evidence) <= 0.0001
            or not 0.0 <= finite("loop_error_m", evidence) <= 0.005
            or not 0.0 <= finite("root_drift_m", evidence) <= 0.001):
        raise RuntimeError("Static, non-looping or drifting animation evidence: " + label)
    if (label not in durations or metrics.get("full_frame_count") != durations[label]+1
            or metrics.get("mixed_triangle_samples") != 112080
            or not 0.0 <= finite("full_frame_root_drift_m") <= 0.001
            or not 0.2 <= finite("mixed_min_area_ratio") <= finite("mixed_max_area_ratio") <= 5.0
            or not 0.0 < finite("mixed_min_normal_cosine") <= 1.000001):
        raise RuntimeError("Incomplete full-frame or mixed-growth evidence: " + label)
    sole = finite("full_frame_min_sole_offset_m")
    if label in ("Walk", "Run") and sole < -0.002:
        raise RuntimeError("Ground full-frame sole penetration: " + label)
    if (metrics.get("frames_sampled") != 5
            or metrics.get("triangle_samples") != 37360
            or not 0.2 <= finite("min_area_ratio") <= finite("max_area_ratio") <= 5.0
            or not 0.0 < finite("min_normal_cosine") <= 1.000001
            or finite("min_full_growth_rms_m") <= 0.0001):
        raise RuntimeError("Animated-body verification rejected: " + label)
