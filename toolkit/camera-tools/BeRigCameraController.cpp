#include "BeRigCameraController.h"

#include <algorithm>
#include <cmath>

#include <include-libassert.h>

#include "BeCamera.h"
#include "BeCameraShot.h"

namespace {
    auto ShortestAngle(float from, float to) -> float {
        return std::fmod(to - from + 540.0f, 360.0f) - 180.0f;
    }
}

BeRigCameraController::BeRigCameraController(BeCamera* camera)
    : _camera(camera)
{}

auto BeRigCameraController::AddShot(std::string name) -> BeCameraShot& {
    return _shots[std::move(name)];
}

auto BeRigCameraController::Play(const std::string& name, bool loop, float speed) -> void {
    const auto it = _shots.find(name);
    if (it == _shots.end()) return;
    _current = &it->second;
    _loop = loop;
    _speed = speed;
    _t = 0.0f;
    _playing = true;
}

auto BeRigCameraController::Pause() -> void {
    _playing = false;
}

auto BeRigCameraController::Resume() -> void {
    _playing = true;
}

auto BeRigCameraController::Stop() -> void {
    _playing = false;
    _t = 0.0f;
}

auto BeRigCameraController::Seek(float seconds) -> void {
    be_assert(_current);
    _t = glm::clamp(seconds, 0.0f, _current->Duration());
}

auto BeRigCameraController::IsFinished() const -> bool {
    be_assert(_current);
    return !_loop && _t >= _current->Duration();
}

auto BeRigCameraController::Update(float deltaTime) -> void {
    if (!_playing || !_current) return;

    const float duration = _current->Duration();
    if (duration <= 0.0f) return;

    _t += deltaTime * _speed;
    if (_t >= duration) {
        if (_loop) _t = std::fmod(_t, duration);
        else       { _t = duration; _playing = false; }
    }

    const BeCameraShotSample sample = _current->Sample(_t);

    const float len = glm::length(sample.LookDir);
    if (len > 1e-5f) {
        const glm::vec3 d = sample.LookDir / len;
        const float yaw   = glm::degrees(std::atan2(d.x, d.z));
        const float pitch = glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f)));
        if (AimDamping > 0.0f) {
            const glm::vec3 euler = _camera->GetEuler();
            const float alpha = 1.0f - std::exp(-AimDamping * deltaTime);
            const float newYaw   = euler.x + ShortestAngle(euler.x, yaw) * alpha;
            const float newPitch = euler.y + (pitch - euler.y) * alpha;
            _camera->SetEuler(newYaw, newPitch);
        } else {
            _camera->SetEuler(yaw, pitch);
        }
    }

    if (sample.HasFov) _camera->Fov = sample.Fov;

    _camera->Position = sample.Position;
    _camera->Update();
}
