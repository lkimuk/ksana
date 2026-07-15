#ifdef _WIN32

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <UIAutomation.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cwctype>
#include <iostream>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {

template<typename T>
class com_ptr {
public:
  com_ptr() = default;
  com_ptr(const com_ptr&) = delete;
  com_ptr& operator=(const com_ptr&) = delete;
  ~com_ptr() {
    if (value_ != nullptr) {
      value_->Release();
    }
  }

  [[nodiscard]] T* get() const noexcept { return value_; }
  [[nodiscard]] T** put() noexcept { return &value_; }
  [[nodiscard]] explicit operator bool() const noexcept { return value_ != nullptr; }

private:
  T* value_ = nullptr;
};

class com_runtime {
public:
  com_runtime() : result_(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
  ~com_runtime() {
    if (SUCCEEDED(result_)) {
      CoUninitialize();
    }
  }
  [[nodiscard]] bool ready() const noexcept {
    return SUCCEEDED(result_) || result_ == RPC_E_CHANGED_MODE;
  }

private:
  HRESULT result_ = E_FAIL;
};

std::string utf8(std::wstring_view value) {
  if (value.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    nullptr,
    0,
    nullptr,
    nullptr);
  if (size <= 0) {
    return "<conversion-failed>";
  }
  std::string result(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    result.data(),
    size,
    nullptr,
    nullptr);
  return result;
}

std::wstring bstr_value(BSTR value) {
  if (value == nullptr) {
    return {};
  }
  std::wstring result(value, SysStringLen(value));
  SysFreeString(value);
  return result;
}

std::set<DWORD> weixin_processes() {
  std::set<DWORD> result;
  const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    return result;
  }
  PROCESSENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  if (Process32FirstW(snapshot, &entry)) {
    do {
      std::wstring name(entry.szExeFile);
      std::ranges::transform(name, name.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
      });
      if (name == L"weixin.exe") {
        result.insert(entry.th32ProcessID);
      }
    } while (Process32NextW(snapshot, &entry));
  }
  CloseHandle(snapshot);
  return result;
}

struct window_info {
  HWND hwnd = nullptr;
  DWORD pid = 0;
  bool visible = false;
  std::wstring class_name;
  std::wstring title;
};

std::wstring window_text(HWND hwnd) {
  const int length = GetWindowTextLengthW(hwnd);
  std::wstring result(static_cast<std::size_t>(std::max(length, 0)) + 1, L'\0');
  if (length > 0) {
    GetWindowTextW(hwnd, result.data(), length + 1);
  }
  result.resize(static_cast<std::size_t>(std::max(length, 0)));
  return result;
}

std::wstring window_class(HWND hwnd) {
  std::vector<wchar_t> buffer(512);
  const int length = GetClassNameW(hwnd, buffer.data(), static_cast<int>(buffer.size()));
  return length > 0 ? std::wstring(buffer.data(), length) : std::wstring {};
}

std::vector<window_info> weixin_windows(const std::set<DWORD>& process_ids) {
  struct state {
    const std::set<DWORD>* process_ids = nullptr;
    std::vector<window_info>* windows = nullptr;
  } state {&process_ids, nullptr};
  std::vector<window_info> result;
  state.windows = &result;
  EnumWindows([](HWND hwnd, LPARAM parameter) -> BOOL {
    auto& state = *reinterpret_cast<struct state*>(parameter);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!state.process_ids->contains(pid)) {
      return TRUE;
    }
    state.windows->push_back({
      .hwnd = hwnd,
      .pid = pid,
      .visible = IsWindowVisible(hwnd) != FALSE,
      .class_name = window_class(hwnd),
      .title = window_text(hwnd),
    });
    return TRUE;
  }, reinterpret_cast<LPARAM>(&state));
  return result;
}

std::string control_type_name(CONTROLTYPEID type) {
  switch (type) {
  case UIA_ButtonControlTypeId: return "Button";
  case UIA_CalendarControlTypeId: return "Calendar";
  case UIA_CheckBoxControlTypeId: return "CheckBox";
  case UIA_ComboBoxControlTypeId: return "ComboBox";
  case UIA_EditControlTypeId: return "Edit";
  case UIA_HyperlinkControlTypeId: return "Hyperlink";
  case UIA_ImageControlTypeId: return "Image";
  case UIA_ListItemControlTypeId: return "ListItem";
  case UIA_ListControlTypeId: return "List";
  case UIA_MenuControlTypeId: return "Menu";
  case UIA_MenuBarControlTypeId: return "MenuBar";
  case UIA_MenuItemControlTypeId: return "MenuItem";
  case UIA_PaneControlTypeId: return "Pane";
  case UIA_ProgressBarControlTypeId: return "ProgressBar";
  case UIA_RadioButtonControlTypeId: return "RadioButton";
  case UIA_ScrollBarControlTypeId: return "ScrollBar";
  case UIA_SliderControlTypeId: return "Slider";
  case UIA_SpinnerControlTypeId: return "Spinner";
  case UIA_StatusBarControlTypeId: return "StatusBar";
  case UIA_TabControlTypeId: return "Tab";
  case UIA_TabItemControlTypeId: return "TabItem";
  case UIA_TextControlTypeId: return "Text";
  case UIA_ToolBarControlTypeId: return "ToolBar";
  case UIA_ToolTipControlTypeId: return "ToolTip";
  case UIA_TreeControlTypeId: return "Tree";
  case UIA_TreeItemControlTypeId: return "TreeItem";
  case UIA_CustomControlTypeId: return "Custom";
  case UIA_GroupControlTypeId: return "Group";
  case UIA_ThumbControlTypeId: return "Thumb";
  case UIA_DataGridControlTypeId: return "DataGrid";
  case UIA_DataItemControlTypeId: return "DataItem";
  case UIA_DocumentControlTypeId: return "Document";
  case UIA_SplitButtonControlTypeId: return "SplitButton";
  case UIA_WindowControlTypeId: return "Window";
  default: return "Unknown";
  }
}

struct element_info {
  std::wstring name;
  std::wstring class_name;
  std::wstring automation_id;
  CONTROLTYPEID control_type = 0;
  BOOL enabled = FALSE;
  BOOL offscreen = FALSE;
  UIA_HWND native_handle = 0;
};

element_info inspect(IUIAutomationElement* element) {
  element_info result;
  BSTR value = nullptr;
  if (SUCCEEDED(element->get_CurrentName(&value))) {
    result.name = bstr_value(value);
  }
  value = nullptr;
  if (SUCCEEDED(element->get_CurrentClassName(&value))) {
    result.class_name = bstr_value(value);
  }
  value = nullptr;
  if (SUCCEEDED(element->get_CurrentAutomationId(&value))) {
    result.automation_id = bstr_value(value);
  }
  element->get_CurrentControlType(&result.control_type);
  element->get_CurrentIsEnabled(&result.enabled);
  element->get_CurrentIsOffscreen(&result.offscreen);
  element->get_CurrentNativeWindowHandle(&result.native_handle);
  return result;
}

bool candidate(const element_info& info) {
  std::wstring text = info.name + L" " + info.class_name + L" " + info.automation_id;
  std::ranges::transform(text, text.begin(), [](wchar_t ch) {
    return static_cast<wchar_t>(std::towlower(ch));
  });
  return info.control_type == UIA_EditControlTypeId ||
         info.control_type == UIA_ButtonControlTypeId ||
         text.find(L"mmui::") != std::wstring::npos ||
         text.find(L"chatinput") != std::wstring::npos ||
         text.find(L"search") != std::wstring::npos ||
         text.find(L"\u641c\u7d22") != std::wstring::npos ||
         text.find(L"\u53d1\u9001") != std::wstring::npos;
}

struct walk_stats {
  std::size_t nodes = 0;
  std::size_t candidates = 0;
  std::size_t max_depth = 0;
  bool truncated = false;
};

void walk(IUIAutomationTreeWalker* walker,
  IUIAutomationElement* element,
  std::size_t depth,
  std::size_t depth_limit,
  std::size_t node_limit,
  walk_stats& stats) {
  if (element == nullptr || stats.nodes >= node_limit) {
    stats.truncated = stats.nodes >= node_limit;
    return;
  }
  ++stats.nodes;
  stats.max_depth = std::max(stats.max_depth, depth);
  const auto info = inspect(element);
  if (candidate(info)) {
    ++stats.candidates;
    std::cout << "  candidate depth=" << depth
              << " type=" << control_type_name(info.control_type)
              << " class=\"" << utf8(info.class_name) << "\""
              << " automation_id=\"" << utf8(info.automation_id) << "\""
              << " name=\"" << utf8(info.name) << "\""
              << " enabled=" << (info.enabled ? "yes" : "no")
              << " offscreen=" << (info.offscreen ? "yes" : "no")
              << " hwnd=0x" << std::hex << reinterpret_cast<std::uintptr_t>(info.native_handle)
              << std::dec << '\n';
  }
  if (depth >= depth_limit) {
    return;
  }

  com_ptr<IUIAutomationElement> child;
  if (FAILED(walker->GetFirstChildElement(element, child.put())) || !child) {
    return;
  }
  IUIAutomationElement* current = child.get();
  current->AddRef();
  while (current != nullptr && stats.nodes < node_limit) {
    walk(walker, current, depth + 1, depth_limit, node_limit, stats);
    com_ptr<IUIAutomationElement> sibling;
    walker->GetNextSiblingElement(current, sibling.put());
    current->Release();
    current = sibling.get();
    if (current != nullptr) {
      current->AddRef();
    }
  }
}

void inspect_view(IUIAutomation* automation,
  IUIAutomationElement* root,
  std::string_view name,
  HRESULT (STDMETHODCALLTYPE IUIAutomation::*getter)(IUIAutomationTreeWalker**)) {
  com_ptr<IUIAutomationTreeWalker> walker;
  const HRESULT result = (automation->*getter)(walker.put());
  if (FAILED(result) || !walker) {
    std::cout << "view=" << name << " unavailable hr=0x" << std::hex
              << static_cast<unsigned long>(result) << std::dec << '\n';
    return;
  }
  walk_stats stats;
  walk(walker.get(), root, 0, 20, 10000, stats);
  std::cout << "view=" << name << " nodes=" << stats.nodes
            << " candidates=" << stats.candidates
            << " max_depth=" << stats.max_depth
            << " truncated=" << (stats.truncated ? "yes" : "no") << '\n';
}

} // namespace

int main() try {
  std::cout << std::unitbuf;
  const auto process_ids = weixin_processes();
  if (process_ids.empty()) {
    std::cerr << "Weixin.exe is not running\n";
    return 1;
  }
  const auto windows = weixin_windows(process_ids);
  std::cout << "weixin_processes=" << process_ids.size()
            << " top_level_windows=" << windows.size() << '\n';
  for (const auto& window : windows) {
    std::cout << "window pid=" << window.pid
              << " hwnd=0x" << std::hex << reinterpret_cast<std::uintptr_t>(window.hwnd)
              << std::dec << " visible=" << (window.visible ? "yes" : "no")
              << " class=\"" << utf8(window.class_name) << "\""
              << " title=\"" << utf8(window.title) << "\"\n";
  }

  const auto selected = std::ranges::find_if(windows, [](const window_info& window) {
    return window.visible && window.class_name == L"Qt51514QWindowIcon";
  });
  if (selected == windows.end()) {
    std::cerr << "no visible Qt51514QWindowIcon Weixin window found\n";
    return 1;
  }

  com_runtime runtime;
  if (!runtime.ready()) {
    std::cerr << "COM initialization failed\n";
    return 1;
  }
  com_ptr<IUIAutomation> automation;
  HRESULT result = CoCreateInstance(
    CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(automation.put()));
  if (FAILED(result) || !automation) {
    std::cerr << "CUIAutomation creation failed hr=0x" << std::hex
              << static_cast<unsigned long>(result) << std::dec << '\n';
    return 1;
  }
  com_ptr<IUIAutomationElement> root;
  result = automation.get()->ElementFromHandle(selected->hwnd, root.put());
  if (FAILED(result) || !root) {
    std::cerr << "ElementFromHandle failed hr=0x" << std::hex
              << static_cast<unsigned long>(result) << std::dec << '\n';
    return 1;
  }

  const auto root_info = inspect(root.get());
  std::cout << "root type=" << control_type_name(root_info.control_type)
            << " class=\"" << utf8(root_info.class_name) << "\""
            << " automation_id=\"" << utf8(root_info.automation_id) << "\""
            << " name=\"" << utf8(root_info.name) << "\"\n";
  inspect_view(automation.get(), root.get(), "raw", &IUIAutomation::get_RawViewWalker);
  inspect_view(automation.get(), root.get(), "control", &IUIAutomation::get_ControlViewWalker);
  inspect_view(automation.get(), root.get(), "content", &IUIAutomation::get_ContentViewWalker);
  return 0;
} catch (const std::exception& error) {
  std::cerr << "probe failed: " << error.what() << '\n';
  return 1;
}

#else

#include <iostream>

int main() {
  std::cerr << "probe_weixin_uia is Windows-only\n";
  return 1;
}

#endif
