#include "../contracts/history.h"

namespace arthuritis {

void History::visit(uint32_t id) {
    if (id == 0) return;
    
    // If id is already current, do nothing
    if (m_position >= 0 && static_cast<size_t>(m_position) < m_ids.size() && m_ids[m_position] == id) {
        return;
    }
    
    // Drop everything that could be reached with forward()
    if (m_position >= 0) {
        m_ids.erase(m_ids.begin() + m_position + 1, m_ids.end());
    } else {
        m_ids.clear();
    }
    
    // Add the new id
    m_ids.push_back(id);
    m_position = static_cast<int>(m_ids.size()) - 1;
    
    // Update m_recent: remove old id if exists, add new id at front
    for (auto it = m_recent.begin(); it != m_recent.end(); ) {
        if (*it == id) {
            it = m_recent.erase(it);
        } else {
            ++it;
        }
    }
    m_recent.insert(m_recent.begin(), id);
    
    // Keep at most 200 ids
    while (m_ids.size() > 200) {
        m_ids.erase(m_ids.begin());
        --m_position;
    }
    if (m_position < 0) m_position = 0;
}

uint32_t History::current() const {
    if (m_position >= 0 && static_cast<size_t>(m_position) < m_ids.size()) {
        return m_ids[m_position];
    }
    return 0;
}

bool History::canGoBack() const {
    return m_position > 0;
}

bool History::canGoForward() const {
    return m_position >= 0 && static_cast<size_t>(m_position + 1) < m_ids.size();
}

uint32_t History::back() {
    if (!canGoBack()) {
        return current();
    }
    --m_position;
    return m_ids[m_position];
}

uint32_t History::forward() {
    if (!canGoForward()) {
        return current();
    }
    ++m_position;
    return m_ids[m_position];
}

std::vector<uint32_t> History::recent(int count) const {
    std::vector<uint32_t> result;
    if (count <= 0) return result;
    
    // m_recent is already newest first, each id only once
    int actualCount = std::min(count, static_cast<int>(m_recent.size()));
    for (int i = 0; i < actualCount; ++i) {
        result.push_back(m_recent[i]);
    }
    return result;
}

void History::forget(uint32_t id) {
    if (id == 0) return;
    
    // Remove from m_ids and update position
    for (size_t i = 0; i < m_ids.size(); ++i) {
        if (m_ids[i] == id) {
            m_ids.erase(m_ids.begin() + i);
            if (static_cast<int>(i) <= m_position) {
                --m_position;
            }
            --i; // Adjust index since we removed an element
        }
    }
    
    // Remove from m_recent
    for (auto it = m_recent.begin(); it != m_recent.end(); ) {
        if (*it == id) {
            it = m_recent.erase(it);
        } else {
            ++it;
        }
    }
    
    // Remove adjacent duplicates
    for (size_t i = 1; i < m_ids.size(); ) {
        if (m_ids[i] == m_ids[i - 1]) {
            m_ids.erase(m_ids.begin() + i);
            if (static_cast<int>(i) <= m_position) {
                --m_position;
            }
        } else {
            ++i;
        }
    }
    
    // If current was removed and there are still ids, set current to previous or first
    if (m_position < 0 && !m_ids.empty()) {
        m_position = 0;
    }
    if (m_position >= static_cast<int>(m_ids.size())) {
        m_position = static_cast<int>(m_ids.size()) - 1;
    }
}

} // namespace arthuritis
