#pragma once
#include <cstdlib>
#include <string>
#if defined(__linux__) && defined(__aarch64__)
#include <dlfcn.h>
#endif

class KoalaVision {
  void *handle_ = nullptr;
  void *model_ = nullptr;
  using Run = int (*)(void *, const void *, unsigned, float *, unsigned);
  Run run_ = nullptr;
  void (*release_)(void *) = nullptr;

public:
  KoalaVision() = default;
  KoalaVision(const KoalaVision &) = delete;
  KoalaVision &operator=(const KoalaVision &) = delete;
  void open(const std::string &path) {
#if defined(__linux__) && defined(__aarch64__)
    const char *dir = std::getenv("MAA_RKNN_DIR");
    if (!dir || *dir != '/' || handle_)
      return;
    handle_ = dlopen((std::string(dir) + "/libkoala.so").c_str(),
                     RTLD_NOW | RTLD_LOCAL);
    if (!handle_)
      return;
    auto init = reinterpret_cast<void *(*)(const char *, const char *)>(
        dlsym(handle_, "koala_open"));
    run_ = reinterpret_cast<Run>(dlsym(handle_, "koala_run"));
    release_ =
        reinterpret_cast<void (*)(void *)>(dlsym(handle_, "koala_close"));
    if (init && run_ && release_)
      model_ = init(dir, path.c_str());
#else
    (void)path;
#endif
  }
  bool run(const void *src, unsigned n, float *dst, unsigned count) const {
    return model_ && run_(model_, src, n, dst, count);
  }
  explicit operator bool() const { return model_ != nullptr; }
  ~KoalaVision() {
#if defined(__linux__) && defined(__aarch64__)
    if (model_)
      release_(model_);
    if (handle_)
      dlclose(handle_);
#endif
  }
};
