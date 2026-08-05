#!/usr/bin/env python3

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "North/src/XBRO/KEMQTT.cpp").read_text(encoding="utf-8")
HEADER = (
    ROOT / "North/include/XAssets/North/XBRO/KEMQTT.h"
).read_text(encoding="utf-8")


def function_body(signature: str, next_signature: str) -> str:
    return SOURCE.split(signature, 1)[1].split(next_signature, 1)[0]


on_message = function_body(
    "void KEMQTT::on_message", "void KEMQTT::WriteResourceToFile"
)
registration = on_message.split(
    'strncmp(msg->topic, topicReg.c_str()', 1
)[1].split(
    'strncmp(msg->topic, topicSetMetric.c_str()', 1
)[0]

assert 'username_pw_set(token.c_str(), password.c_str())' in registration
assert "disconnect()" in registration, (
    "registration must close the register connection before token reconnect"
)
assert "reconnect_async()" not in registration, (
    "registration must not open a second socket while the first is established"
)

on_disconnect = function_body(
    "void KEMQTT::on_disconnect", "void KEMQTT::on_publish"
)
assert "regOK = false" not in on_disconnect, (
    "the token registration state must survive the intentional disconnect"
)

monitor = function_body("void KEMQTT::Monitor", "void KEMQTT::MetricPublish")
restart = function_body(
    "void KEMQTT::RestartConnection", "void KEMQTT::Monitor"
)

assert "registrationDisconnectPending" in HEADER
assert "registrationReconnectRequested" in HEADER
pending_set = registration.index("registrationDisconnectPending = true")
disconnect_call = registration.index("disconnect()")
assert pending_set < disconnect_call, (
    "registration handoff must be marked before closing the register socket"
)
assert "registrationDisconnectPending.exchange(false)" in on_disconnect
assert "registrationReconnectRequested = true" in on_disconnect
assert "registrationReconnectRequested.exchange(false)" in monitor
assert "RestartConnection(true)" in monitor, (
    "the token connection must be rebuilt only after the register socket "
    "disconnect callback completes"
)
assert "RestartConnection(bool preserveRegistration)" in SOURCE
assert 'preserveRegistration ? token.c_str() : "register"' in restart

print("mqtt single connection contract: PASS")
