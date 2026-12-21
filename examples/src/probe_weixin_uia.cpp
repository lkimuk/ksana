#ifdef _WIN32

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <UIAutomation.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

template<typename T>
class com_ptr {
public:
  com_ptr() = default;
  com_ptr(const com_ptr&) = delete;
  com_ptr& operator=(const com_ptr&) = delete;
  com_ptr(com_ptr&& other) noexcept : value_(other.value_) { other.value_ = nullptr; }
  com_ptr& operator=(com_ptr&& other) noexcept {
    if (this != &other) {
      if (value_ != nullptr) {
        value_->Release();
      }
      value_ = other.value_;
      other.value_ = nullptr;
    }
    return *this;
  }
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

std::wstring wide(std::string_view value) {
  if (value.empty()) {
    return {};
  }
  const int size = MultiByteToWideChar(CP_UTF8,
    MB_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    nullptr,
    0);
  if (size <= 0) {
    throw std::runtime_error("invalid UTF-8 command-line value");
  }
  std::wstring result(static_cast<std::size_t>(size), L'\0');
  MultiByteToWideChar(CP_UTF8,
    MB_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    result.data(),
    size);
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

com_ptr<IUIAutomationElement> find_element_by_name(
  IUIAutomation* automation, IUIAutomationElement* root, std::wstring_view name) {
  com_ptr<IUIAutomationElement> result;
  VARIANT value;
  VariantInit(&value);
  value.vt = VT_BSTR;
  value.bstrVal = SysAllocStringLen(name.data(), static_cast<UINT>(name.size()));
  if (value.bstrVal == nullptr) {
    return result;
  }
  com_ptr<IUIAutomationCondition> condition;
  const HRESULT condition_result = automation->CreatePropertyCondition(
    UIA_NamePropertyId, value, condition.put());
  VariantClear(&value);
  if (FAILED(condition_result) || !condition) {
    return result;
  }
  root->FindFirst(TreeScope_Descendants, condition.get(), result.put());
  return result;
}

bool click_element(IUIAutomationElement* element) {
  if (element == nullptr) {
    return false;
  }
  com_ptr<IUIAutomationInvokePattern> invoke;
  if (SUCCEEDED(element->GetCurrentPatternAs(
        UIA_InvokePatternId, IID_PPV_ARGS(invoke.put()))) && invoke) {
    if (SUCCEEDED(invoke.get()->Invoke())) {
      return true;
    }
  }

  RECT rect {};
  if (FAILED(element->get_CurrentBoundingRectangle(&rect)) ||
      rect.right <= rect.left || rect.bottom <= rect.top) {
    return false;
  }
  SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
  INPUT input[2] {};
  input[0].type = INPUT_MOUSE;
  input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
  input[1].type = INPUT_MOUSE;
  input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
  return SendInput(2, input, sizeof(INPUT)) == 2;
}

bool activate_window(HWND hwnd) {
  if (hwnd == nullptr) {
    return false;
  }
  ShowWindow(hwnd, SW_RESTORE);
  const DWORD foreground_thread = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
  const DWORD current_thread = GetCurrentThreadId();
  const bool attached = foreground_thread != 0 && foreground_thread != current_thread &&
                        AttachThreadInput(current_thread, foreground_thread, TRUE) != FALSE;
  BringWindowToTop(hwnd);
  const bool activated = SetForegroundWindow(hwnd) != FALSE;
  SetFocus(hwnd);
  if (attached) {
    AttachThreadInput(current_thread, foreground_thread, FALSE);
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(250));
  return activated || GetForegroundWindow() == hwnd;
}

bool set_clipboard_text(std::wstring_view text) {
  if (!OpenClipboard(nullptr)) {
    return false;
  }
  struct clipboard_guard {
    ~clipboard_guard() { CloseClipboard(); }
  } guard;
  if (!EmptyClipboard()) {
    return false;
  }
  const auto bytes = (text.size() + 1) * sizeof(wchar_t);
  HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (memory == nullptr) {
    return false;
  }
  void* buffer = GlobalLock(memory);
  if (buffer == nullptr) {
    GlobalFree(memory);
    return false;
  }
  std::memcpy(buffer, text.data(), text.size() * sizeof(wchar_t));
  static_cast<wchar_t*>(buffer)[text.size()] = L'\0';
  GlobalUnlock(memory);
  if (SetClipboardData(CF_UNICODETEXT, memory) == nullptr) {
    GlobalFree(memory);
    return false;
  }
  return true;
}

bool send_virtual_keys(std::initializer_list<WORD> keys) {
  std::vector<INPUT> inputs;
  inputs.reserve(keys.size() * 2);
  for (const WORD key : keys) {
    INPUT input {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    inputs.push_back(input);
  }
  for (auto it = keys.end(); it != keys.begin();) {
    --it;
    INPUT input {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = *it;
    input.ki.dwFlags = KEYEVENTF_KEYUP;
    inputs.push_back(input);
  }
  return SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT)) == inputs.size();
}

bool paste_text(std::wstring_view text) {
  if (!set_clipboard_text(text)) {
    return false;
  }
  return send_virtual_keys({VK_CONTROL, 'V'});
}

com_ptr<IUIAutomationElement> find_chat_input(
  IUIAutomation* automation, IUIAutomationElement* root) {
  com_ptr<IUIAutomationElement> result;
  VARIANT value;
  VariantInit(&value);
  value.vt = VT_I4;
  value.lVal = UIA_EditControlTypeId;
  com_ptr<IUIAutomationCondition> condition;
  if (FAILED(automation->CreatePropertyCondition(
        UIA_ControlTypePropertyId, value, condition.put())) || !condition) {
    return result;
  }
  com_ptr<IUIAutomationElementArray> elements;
  if (FAILED(root->FindAll(TreeScope_Descendants, condition.get(), elements.put())) || !elements) {
    return result;
  }

  RECT root_rect {};
  root->get_CurrentBoundingRectangle(&root_rect);
  int length = 0;
  elements.get()->get_Length(&length);
  long long best_score = -1;
  for (int index = 0; index < length; ++index) {
    com_ptr<IUIAutomationElement> candidate;
    if (FAILED(elements.get()->GetElement(index, candidate.put())) || !candidate) {
      continue;
    }
    RECT rect {};
    BOOL enabled = FALSE;
    BOOL offscreen = TRUE;
    candidate.get()->get_CurrentBoundingRectangle(&rect);
    candidate.get()->get_CurrentIsEnabled(&enabled);
    candidate.get()->get_CurrentIsOffscreen(&offscreen);
    const long long width = rect.right - rect.left;
    const long long height = rect.bottom - rect.top;
    if (!enabled || offscreen || width < 100 || height < 20 ||
        rect.top < root_rect.top + (root_rect.bottom - root_rect.top) / 2) {
      continue;
    }
    const long long score = static_cast<long long>(rect.top) * 100000 + width * height;
    if (score > best_score) {
      best_score = score;
      result = std::move(candidate);
    }
  }
  return result;
}

bool send_message(IUIAutomation* automation,
  IUIAutomationElement* root,
  HWND hwnd,
  std::wstring_view target,
  std::wstring_view message) {
  if (!activate_window(hwnd)) {
    std::cerr << "failed to activate Weixin window\n";
    return false;
  }

  if (!send_virtual_keys({VK_CONTROL, 'F'})) {
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(350));
  send_virtual_keys({VK_CONTROL, 'A'});
  send_virtual_keys({VK_DELETE});
  if (!paste_text(target)) {
    std::cerr << "failed to paste target\n";
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(1400));
  if (!send_virtual_keys({VK_RETURN})) {
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(1400));

  auto input = find_chat_input(automation, root);
  if (!input || !click_element(input.get())) {
    std::cerr << "failed to locate chat input\n";
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  send_virtual_keys({VK_CONTROL, 'A'});
  send_virtual_keys({VK_DELETE});
  if (!paste_text(message)) {
    std::cerr << "failed to paste message\n";
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(250));
  if (!send_virtual_keys({VK_RETURN})) {
    return false;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(700));
  return true;
}

} // namespace

int main(int argc, char** argv) try {
  std::cout << std::unitbuf;
  bool click_enter = false;
  std::optional<std::wstring> send_target;
  std::optional<std::wstring> send_text;
  for (int index = 1; index < argc; ++index) {
    const std::string_view arg(argv[index]);
    if (arg == "--click-enter") {
      click_enter = true;
    } else if (arg == "--send-to") {
      if (++index >= argc) {
        throw std::invalid_argument("--send-to requires a value");
      }
      send_target = wide(argv[index]);
    } else if (arg == "--message") {
      if (++index >= argc) {
        throw std::invalid_argument("--message requires a value");
      }
      send_text = wide(argv[index]);
    } else {
      throw std::invalid_argument("unknown option: " + std::string(arg));
    }
  }
  if (send_target.has_value() != send_text.has_value()) {
    throw std::invalid_argument("--send-to and --message must be used together");
  }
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
  if (click_enter) {
    const auto enter = find_element_by_name(automation.get(), root.get(), L"进入微信");
    if (!enter || !click_element(enter.get())) {
      std::cerr << "failed to click enter-weixin button\n";
      return 1;
    }
    std::cout << "clicked enter-weixin button\n";
    std::this_thread::sleep_for(std::chrono::seconds(2));
  }
  if (send_target) {
    if (root_info.class_name == L"mmui::LoginWindow") {
      std::cerr << "Weixin is still on the login window; click enter first\n";
      return 1;
    }
    std::cout << "sending target=\"" << utf8(*send_target) << "\"\n";
    if (!send_message(automation.get(), root.get(), selected->hwnd, *send_target, *send_text)) {
      return 1;
    }
    std::cout << "send input completed\n";
  }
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
