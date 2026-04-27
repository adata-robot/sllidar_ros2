#ifndef ACCESS_PRIVATE_HPP
#define ACCESS_PRIVATE_HPP

// =====================================================================
// [合法私有成員存取後門 - 樣板靜態成員指標版]
// 原理：利用樣板顯式實例化的副作用來初始化靜態變數，進而存取私有成員。
// 符合 C++ 標準，且避開了 ADL friend 函數的連結期問題。
// =====================================================================

// 1. 定義一個存放指標的容器
template <typename Tag>
struct Accessor {
    static typename Tag::type ptr;
};

// 2. 初始化靜態指標 (預設為空)
template <typename Tag>
typename Tag::type Accessor<Tag>::ptr = nullptr;

// 3. 定義一個「小偷」類別，利用它的實例化來進行指標賦值
template <typename Tag, typename Tag::type P>
struct Thief {
    struct Assigner {
        Assigner() {
            Accessor<Tag>::ptr = P;
        }
    };
    // 這個靜態變數的實例化會觸發 Assigner 的建構子
    static Assigner assigner;
};

// 4. 強制編譯器實例化靜態 assigner
template <typename Tag, typename Tag::type P>
typename Thief<Tag, P>::Assigner Thief<Tag, P>::assigner;

// --- 宣告變數存取的巨集 ---
#define DECLARE_PRIVATE_MEMBER_ACCESSOR(TAG_NAME, CLASS_NAME, MEMBER_TYPE, MEMBER_NAME) \
    struct TAG_NAME { typedef MEMBER_TYPE CLASS_NAME::* type; }; \
    template struct Thief<TAG_NAME, &CLASS_NAME::MEMBER_NAME>;

// --- 宣告函數存取的巨集 ---
#define DECLARE_PRIVATE_METHOD_ACCESSOR(TAG_NAME, CLASS_NAME, RET_TYPE, ARGS, METHOD_NAME) \
    struct TAG_NAME { typedef RET_TYPE (CLASS_NAME::* type) ARGS; }; \
    template struct Thief<TAG_NAME, &CLASS_NAME::METHOD_NAME>;

#endif // ACCESS_PRIVATE_HPP
