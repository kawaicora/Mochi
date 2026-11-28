#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <algorithm>
#pragma comment(lib,"pdh.lib")

class CPU
{
public:
    // 禁止拷贝、禁止移动，保证单例唯一
    CPU(const CPU&) = delete;
    CPU& operator=(const CPU&) = delete;
    CPU(CPU&&) = delete;
    CPU& operator=(CPU&&) = delete;

    // 获取全局唯一实例，第一次调用自动初始化PDH
    static CPU& Instance()
    {
        static CPU inst; // C++11保证：局部静态变量初始化线程安全
        return inst;
    }

    // 获取任务管理器同款CPU使用率 0~100，失败返回-1
    float Get()
    {
        if (!m_hQuery || !m_hCounter) return -1.f;

        PDH_STATUS st = PdhCollectQueryData(m_hQuery);
        if (st != ERROR_SUCCESS) return -1.f;

        if (m_firstSample)
        {
            m_firstSample = false;
            return 0.f;
        }

        PDH_FMT_COUNTERVALUE val{};
        st = PdhGetFormattedCounterValue(m_hCounter, PDH_FMT_DOUBLE, nullptr, &val);
        if (st != ERROR_SUCCESS) return -1.f;

        return (float)std::clamp(val.doubleValue, 0.0, 100.0);
    }

private:
    // 构造函数私有，外部无法创建实例
    CPU() : m_hQuery(nullptr), m_hCounter(nullptr), m_firstSample(true)
    {
        if (ERROR_SUCCESS == PdhOpenQueryW(NULL, 0, &m_hQuery))
        {
            const wchar_t* path = L"\\Processor Information(_Total)\\% Processor Utility";
            PdhAddEnglishCounterW(m_hQuery, path, 0, &m_hCounter);
        }
    }

    // 析构函数私有，程序退出自动释放PDH资源
    ~CPU()
    {
        if (m_hQuery)
        {
            PdhCloseQuery(m_hQuery);
            m_hQuery = nullptr;
            m_hCounter = nullptr;
        }
    }

    PDH_HQUERY   m_hQuery;
    PDH_HCOUNTER m_hCounter;
    bool         m_firstSample;
};
