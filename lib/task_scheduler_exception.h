#pragma once
class TTaskSchedulerException {
public:
  explicit TTaskSchedulerException(const char *message) : Message_(message) {}
  auto what() const -> const char * { return Message_; }

private:
  const char *Message_;
};