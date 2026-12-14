"""Adapt a private MLX 0.32.5 source tree before a local build.

Normally MLX uses MTLSharedEvent. On hosts where allocation of shared events
fails, this alternate build waits on command buffer completion instead. The
kernels, model, private memory and security configuration remain unchanged.
The default wheel stays installed and is used first on healthy machines.
"""
from pathlib import Path

def change(file,old,new):
    text=file.read_text()
    if text.count(old)!=1:raise RuntimeError('Unexpected MLX source: '+str(file))
    file.write_text(text.replace(old,new))

def prepare(source):
    base=Path(source)/'mlx/backend/metal'
    # Use the metallib shipped by the exact same MLX release. Compile the C++
    # backend only. find_library() checks the colocated metallib first.
    change(base/'CMakeLists.txt','add_subdirectory(\u0024{CMAKE_CURRENT_SOURCE_DIR}/kernels)',
           '# Use the colocated 0.32.5 wheel kernels.')
    header=base/'event.h'
    change(header,'#include "mlx/event.h"','#include "mlx/event.h"\n#include <condition_variable>\n#include <chrono>')
    change(header,"""  auto* mtl_event() const {
    return mtl_event_.get();
  }""","""  bool ready(uint64_t target) {
    std::lock_guard lock(mutex_);
    return completed_ >= target;
  }""")
    change(header,'  NS::SharedPtr<MTL::SharedEvent> mtl_event_;',"""  std::mutex mutex_;
  std::condition_variable notification_;
  uint64_t completed_ = 0;""")
    event=base/'event.cpp'
    content=event.read_text()
    change(event,content[content.index('EventImpl::EventImpl'):content.index('} // namespace metal')],"""EventImpl::EventImpl(Device&) : error_(nullptr) {}
EventImpl::~EventImpl() = default;

void EventImpl::wait(uint64_t value) {
  std::unique_lock lock(mutex_);
  if (!notification_.wait_for(lock, std::chrono::seconds(60),
                             [&] {return completed_ >= value;}))
    throw std::runtime_error("The model command queue did not finish.");
}
void EventImpl::signal(uint64_t value) {
  {
    std::lock_guard lock(mutex_);
    if (value > completed_) completed_ = value;
  }
  notification_.notify_all();
}

""")
    change(event,"""  auto* mtl_event = cast<metal::EventImpl>().mtl_event();
  return mtl_event->signaledValue() >= value();""","""  return cast<metal::EventImpl>().ready(value());""")
    dev=base/'device.cpp'
    change(dev,"""  buffer_->encodeSignalEvent(event.cast<EventImpl>().mtl_event(), value);
  signal_events_.push_back({std::move(event), value});""","""  signal_events_.push_back({std::move(event), value});
  // Submit before a consumer on another stream can wait for this ticket.
  commit();""")
    change(dev,"  buffer_->encodeWait(event.cast<EventImpl>().mtl_event(), value);","  event.cast<EventImpl>().wait(value);")
    a=dev.read_text()
    # Notify on both success and error, *after* the original propagation logic.
    change(dev,a[a.index("        // Metal won't signal"):a.index('      });\n  buffer_->commit();',a.index("        // Metal won't signal"))],
        """        for (auto& [event, value] : signal_events) {
          event.cast<EventImpl>().signal(value);
        }
""")
if __name__=='__main__':
    import sys
    prepare(Path(sys.argv[1]))
