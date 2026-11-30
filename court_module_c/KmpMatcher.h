#ifndef COURT_KMP_MATCHER_H
#define COURT_KMP_MATCHER_H

#include <cstddef>
#include <string>
#include <vector>

// 手写 KMP：构造时用 O(m) 时间建立前缀表，每次扫描正文用 O(n) 时间。
// n、m 均为字节数；正文与模式串使用相同编码，UTF-8 内容按原字节匹配。
class KmpMatcher {
public:
    // 空模式串抛出 std::invalid_argument；空白字符可作为普通模式匹配。
    explicit KmpMatcher(const std::string& pattern);

    bool contains(const std::string& text) const;
    bool contains(const std::string& text, std::size_t* bytesScanned,
                  std::size_t* comparisons) const;

    // prefix[i] 是 pattern[0..i] 最长相等真前后缀的字节长度。
    // 返回只读引用，仅在本匹配器对象存活且未被重新赋值时使用。
    const std::vector<std::size_t>& prefixTable() const;

private:
    std::string pattern_;
    std::vector<std::size_t> prefix_;
};

#endif
