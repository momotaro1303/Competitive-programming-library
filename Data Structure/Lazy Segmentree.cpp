// 遅延評価セグメント木
/*
    区間最小値・最大値・区間和を管理
    0-indexed、すべて半開区間 [a,b)

    set(i,x)          : i番目をxにセット（build前） O(1)
    build()           : セグ木構築                 O(N)
    Add(a,b,x)        : [a,b) に x を加算          O(log N)
    update(a,b,x)     : [a,b) をすべて x に変更    O(log N)
    query_min(a,b)    : [a,b) の最小値             O(log N)
    query_max(a,b)    : [a,b) の最大値             O(log N)
    query_sum(a,b)    : [a,b) の総和               O(log N)

    find_rightest(a,b,x):
        [a,b) で x以下の要素を持つ最右位置         O(log N)
        存在しなければ a-1

    find_leftest(a,b,x):
        [a,b) で x以下の要素を持つ最左位置         O(log N)
        存在しなければ b

    使用例：
    RMQ<ll> rmq(N);
    rep(i,N) rmq.set(i,A[i]);
    rmq.build();

    rmq.Add(l,r,x);
    rmq.update(l,r,x);

    cout << rmq.query_min(l,r) << endl;
    cout << rmq.query_max(l,r) << endl;
    cout << rmq.query_sum(l,r) << endl;

    cout << rmq.find_rightest(l,r,x) << endl;
    cout << rmq.find_leftest(l,r,x) << endl;
*/

template <typename T>
struct RMQ {
    const T INF = numeric_limits<T>::max();
    const T NINF = numeric_limits<T>::lowest();

    int n = 1;
    int size_;

    vector<T> dat_min;
    vector<T> dat_max;
    vector<T> dat_sum;

    // 区間加算
    vector<T> lazy_add;

    // 区間代入
    vector<T> lazy_set;
    vector<bool> has_set;


    RMQ(int n_) : size_(n_) {
        while (n < n_) n *= 2;

        dat_min.assign(2 * n - 1, INF);
        dat_max.assign(2 * n - 1, NINF);
        dat_sum.assign(2 * n - 1, 0);

        lazy_add.assign(n - 1, 0);
        lazy_set.assign(n - 1, 0);
        has_set.assign(n - 1, false);
    }


    // build前に使用
    void set(int i, T x) {
        int k = i + n - 1;

        dat_min[k] = x;
        dat_max[k] = x;
        dat_sum[k] = x;
    }


    // 左右の子ノードから親ノードの値を再計算
    void pull(int k) {
        int lc = 2 * k + 1;
        int rc = 2 * k + 2;

        dat_min[k] = min(dat_min[lc], dat_min[rc]);
        dat_max[k] = max(dat_max[lc], dat_max[rc]);
        dat_sum[k] = dat_sum[lc] + dat_sum[rc];
    }


    void build() {
        for (int k = n - 2; k >= 0; k--) {
            pull(k);
        }
    }


    // ノードkを値xで全て上書き
    // len：ノードkが管理する区間の長さ
    void apply_set(int k, T x, int len) {
        dat_min[k] = x;
        dat_max[k] = x;
        dat_sum[k] = x * len;

        if (len == 1) return;  // 葉

        lazy_set[k] = x;
        has_set[k] = true;

        // それ以前の加算情報は消える
        lazy_add[k] = 0;
    }


    // ノードkにxを加算
    // len：ノードkが管理する区間の長さ
    void apply_add(int k, T x, int len) {
        dat_min[k] += x;
        dat_max[k] += x;
        dat_sum[k] += x * len;

        if (len == 1) return;  // 葉

        if (has_set[k]) {
            lazy_set[k] += x;
        } else {
            lazy_add[k] += x;
        }
    }


    // 遅延情報を子に伝播
    void eval(int k, int len) {
        if (len == 1) return;  // 葉

        int lc = 2 * k + 1;
        int rc = 2 * k + 2;

        // 代入を先に伝える
        if (has_set[k]) {
            apply_set(lc, lazy_set[k], len / 2);
            apply_set(rc, lazy_set[k], len / 2);

            has_set[k] = false;
        }

        // 加算を伝える
        if (lazy_add[k] != 0) {
            apply_add(lc, lazy_add[k], len / 2);
            apply_add(rc, lazy_add[k], len / 2);

            lazy_add[k] = 0;
        }
    }


    // --------------------
    // 区間加算
    // --------------------

    void Add(int a, int b, T x, int k, int l, int r) {
        if (r <= a || b <= l) return;

        if (a <= l && r <= b) {
            apply_add(k, x, r - l);
            return;
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        Add(a, b, x, 2 * k + 1, l, mid);
        Add(a, b, x, 2 * k + 2, mid, r);

        pull(k);
    }


    void Add(int a, int b, T x) {
        Add(a, b, x, 0, 0, n);
    }


    // --------------------
    // 区間代入
    // --------------------

    void update(int a, int b, T x, int k, int l, int r) {
        if (r <= a || b <= l) return;

        if (a <= l && r <= b) {
            apply_set(k, x, r - l);
            return;
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        update(a, b, x, 2 * k + 1, l, mid);
        update(a, b, x, 2 * k + 2, mid, r);

        pull(k);
    }


    void update(int a, int b, T x) {
        update(a, b, x, 0, 0, n);
    }


    // --------------------
    // 区間最小値
    // --------------------

    T query_min_sub(int a, int b, int k, int l, int r) {
        if (r <= a || b <= l) {
            return INF;
        }

        if (a <= l && r <= b) {
            return dat_min[k];
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        T vl = query_min_sub(a, b, 2 * k + 1, l, mid);
        T vr = query_min_sub(a, b, 2 * k + 2, mid, r);

        return min(vl, vr);
    }


    T query_min(int a, int b) {
        return query_min_sub(a, b, 0, 0, n);
    }


    // --------------------
    // 区間最大値
    // --------------------

    T query_max_sub(int a, int b, int k, int l, int r) {
        if (r <= a || b <= l) {
            return NINF;
        }

        if (a <= l && r <= b) {
            return dat_max[k];
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        T vl = query_max_sub(a, b, 2 * k + 1, l, mid);
        T vr = query_max_sub(a, b, 2 * k + 2, mid, r);

        return max(vl, vr);
    }


    T query_max(int a, int b) {
        return query_max_sub(a, b, 0, 0, n);
    }


    // --------------------
    // 区間和
    // --------------------

    T query_sum_sub(int a, int b, int k, int l, int r) {
        if (r <= a || b <= l) {
            return 0;
        }

        if (a <= l && r <= b) {
            return dat_sum[k];
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        T vl = query_sum_sub(a, b, 2 * k + 1, l, mid);
        T vr = query_sum_sub(a, b, 2 * k + 2, mid, r);

        return vl + vr;
    }


    T query_sum(int a, int b) {
        return query_sum_sub(a, b, 0, 0, n);
    }


    // --------------------
    // x以下の最右位置
    // --------------------

    int find_rightest(int a, int b, T x) {
        return find_rightest_sub(a, b, x, 0, 0, n);
    }


    int find_rightest_sub(int a, int b, T x,
                          int k, int l, int r)
    {
        if (r <= a || b <= l || dat_min[k] > x) {
            return a - 1;
        }

        if (r - l == 1) {
            return l;
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        // 右側から探す
        int vr = find_rightest_sub(
            a, b, x,
            2 * k + 2,
            mid, r
        );

        if (vr != a - 1) return vr;

        return find_rightest_sub(
            a, b, x,
            2 * k + 1,
            l, mid
        );
    }


    // --------------------
    // x以下の最左位置
    // --------------------

    int find_leftest(int a, int b, T x) {
        return find_leftest_sub(a, b, x, 0, 0, n);
    }


    int find_leftest_sub(int a, int b, T x,
                         int k, int l, int r)
    {
        if (r <= a || b <= l || dat_min[k] > x) {
            return b;
        }

        if (r - l == 1) {
            return l;
        }

        eval(k, r - l);

        int mid = (l + r) / 2;

        // 左側から探す
        int vl = find_leftest_sub(
            a, b, x,
            2 * k + 1,
            l, mid
        );

        if (vl != b) return vl;

        return find_leftest_sub(
            a, b, x,
            2 * k + 2,
            mid, r
        );
    }


    // --------------------
    // debug
    // --------------------

    T operator[](int a) {
        return query_min(a, a + 1);
    }


    void print() {
        for (int i = 0; i < size_; i++) {
            cout << (*this)[i];
            if (i + 1 != size_) cout << ",";
        }
        cout << endl;
    }
};
