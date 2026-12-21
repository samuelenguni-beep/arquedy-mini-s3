#pragma once
namespace phone {
// Prefer the reference API. Older NimBLE releases take pointers and the
// server must not delete our static callback during deinit.
namespace detail {
template<class Target, class Handler, class... LegacyArgs>
auto bind(int, Target& target, Handler& handler, LegacyArgs...)
    -> decltype(target.setCallbacks(handler)) {
  target.setCallbacks(handler);
}
template<class Target, class Handler, class... LegacyArgs>
void bind(long, Target& target, Handler& handler, LegacyArgs... args) {
  target.setCallbacks(&handler, args...);
}
}
template<class Server, class Handler>
void bindServer(Server& server, Handler& handler) {
  detail::bind(0, server, handler, false);
}
template<class Characteristic, class Handler>
void bindMedia(Characteristic& media, Handler& handler) {
  detail::bind(0, media, handler);
}
}
