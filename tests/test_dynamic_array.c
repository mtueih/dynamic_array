/*
 * Copyright (c) 2026 mtueih
 *
 * SPDX-License-Identifier: MIT
 */


/*-----------------------------------------------------------------------------
 * 头文件包含
 *---------------------------------------------------------------------------*/
#include "dynamic_array.h"
#include "unity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/*-----------------------------------------------------------------------------
 * Unity 测试框架适配
 *---------------------------------------------------------------------------*/

/* 断言计数器。Unity 负责判定、输出失败位置并终止当前测试函数。 */
static int tests_passed = 0;
static int tests_failed = 0;

/**
 * 兼容原有测试写法的断言宏：
 * 先打印单条断言结果，再交给 Unity 记录。
 * 失败时 Unity 会终止当前测试函数，后续断言不再执行。
 */
#define CHECK(condition, test_name) \
	do { \
		bool check_ok = (condition); \
		if (check_ok) { \
			printf("✓ PASS: %s\n", (test_name)); \
			tests_passed++; \
		} else { \
			printf("✗ FAIL: %s\n", (test_name)); \
			tests_failed++; \
		} \
		TEST_ASSERT_TRUE_MESSAGE(check_ok, (test_name)); \
	} while (0)

/* Unity 在每个测试用例前后调用，当前无需额外准备/清理。 */
void setUp(void) {}
void tearDown(void) {}

/* 辅助函数。 */

/* 打印整数数组内容 */
static void print_int_array(darr_adt *darr) {
	printf("[");
	for (size_t i = 0; i < darr_length(darr); i++) {
		int *val = (int*)darr_at(darr, i);
		if (val) {
			printf("%d", *val);
			if (i < darr_length(darr) - 1) printf(", ");
		}
	}
	printf("]\n");
}

/* 谓词函数：检查元素是否等于某个值 */
static bool predicate_equals(const void *elem, void *ctx) {
	int target = *(int*)ctx;
	int value = *(const int*)elem;
	return value == target;
}

/* 比较函数：用于排序 */
static int compare_ints(const void *a, const void *b, void *ctx) {
	(void)ctx;
	int va = *(const int*)a;
	int vb = *(const int*)b;
	return va - vb;
}

/* 遍历回调函数 */
static void print_element(void *elem, void *ctx) {
	(void)ctx;
	printf("%d ", *(int*)elem);
}

/* 线性同余伪随机数生成器（LCG），保证不同平台上的测试数据一致。 */
static unsigned int rng_state = 0;

static void rng_seed(unsigned int seed) {
	rng_state = seed;
}

static unsigned int rng_next(void) {
	rng_state = rng_state * 1664525u + 1013904223u;
	return rng_state;
}

/* 对照标准库 qsort 使用的比较函数。 */
static int qsort_compare_ints(const void *a, const void *b) {
	int va = *(const int*)a;
	int vb = *(const int*)b;
	return (va > vb) - (va < vb);
}


/*-----------------------------------------------------------------------------
 * 测试函数
 *---------------------------------------------------------------------------*/

/* 测试创建和销毁 */
static void test_create_destroy(void) {
	printf("\n=== 测试: 创建和销毁 ===\n");

	/* 测试正常创建 */
	darr_adt *darr = darr_create(sizeof(int), 10);
	CHECK(darr != NULL, "创建动态数组成功");
	CHECK(darr_capacity(darr) >= 10, "初始容量正确");
	CHECK(darr_length(darr) == 0, "初始长度为0");
	CHECK(darr_is_empty(darr), "数组为空");
	darr_destroy(darr);

	/* 测试创建空数组 */
	darr = darr_create(sizeof(int), 0);
	CHECK(darr != NULL, "创建空数组成功");
	CHECK(darr_capacity(darr) == 0, "空数组容量为0");
	darr_destroy(darr);

	/* 测试无效参数 */
	darr = darr_create(0, 10);
	CHECK(darr == NULL, "元素大小为0时创建失败");
}

/* 测试追加元素 */
static void test_append(void) {
	printf("\n=== 测试: 追加元素 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 0);
	CHECK(darr != NULL, "创建数组成功");

	/* 追加单个元素 */
	int val1 = 10, val2 = 20, val3 = 30;
	int ret = darr_append(darr, &val1);
	CHECK(ret == DARR_SUCCESS, "追加第一个元素成功");

	ret = darr_append(darr, &val2);
	CHECK(ret == DARR_SUCCESS, "追加第二个元素成功");

	ret = darr_append(darr, &val3);
	CHECK(ret == DARR_SUCCESS, "追加第三个元素成功");

	CHECK(darr_length(darr) == 3, "长度为3");

	/* 验证元素值 */
	int *elem = (int*)darr_at(darr, 0);
	CHECK(elem != NULL && *elem == 10, "第一个元素值为10");

	elem = (int*)darr_at(darr, 1);
	CHECK(elem != NULL && *elem == 20, "第二个元素值为20");

	elem = (int*)darr_at(darr, 2);
	CHECK(elem != NULL && *elem == 30, "第三个元素值为30");

	/* 追加多个元素 */
	int vals[] = {40, 50, 60};
	ret = darr_append_n(darr, vals, 3);
	CHECK(ret == DARR_SUCCESS, "追加多个元素成功");
	CHECK(darr_length(darr) == 6, "长度为6");

	darr_destroy(darr);
}

/* 测试插入元素 */
static void test_insert(void) {
	printf("\n=== 测试: 插入元素 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);

	/* 在开头插入 */
	int val = 100;
	int ret = darr_insert(darr, 0, &val);
	CHECK(ret == DARR_SUCCESS, "在开头插入成功");

	/* 在末尾插入 */
	val = 200;
	ret = darr_insert(darr, 1, &val);
	CHECK(ret == DARR_SUCCESS, "在末尾插入成功");

	/* 在中间插入 */
	val = 150;
	ret = darr_insert(darr, 1, &val);
	CHECK(ret == DARR_SUCCESS, "在中间插入成功");

	CHECK(darr_length(darr) == 3, "长度为3");

	int *elem = (int*)darr_at(darr, 0);
	CHECK(elem != NULL && *elem == 100, "第一个元素为100");

	elem = (int*)darr_at(darr, 1);
	CHECK(elem != NULL && *elem == 150, "第二个元素为150");

	elem = (int*)darr_at(darr, 2);
	CHECK(elem != NULL && *elem == 200, "第三个元素为200");

	/* 测试越界插入 */
	val = 999;
	ret = darr_insert(darr, 10, &val);
	CHECK(ret == DARR_INVALID_PARAM, "越界插入返回错误");

	darr_destroy(darr);
}

/* 测试删除元素 */
static void test_remove(void) {
	printf("\n=== 测试: 删除元素 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);

	/* 先添加一些元素 */
	int vals[] = {10, 20, 30, 40, 50};
	darr_append_n(darr, vals, 5);

	/* 删除单个元素 */
	int ret = darr_remove(darr, 2);
	CHECK(ret == DARR_SUCCESS, "删除索引2的元素成功");
	CHECK(darr_length(darr) == 4, "删除后长度为4");

	int *elem = (int*)darr_at(darr, 2);
	CHECK(elem != NULL && *elem == 40, "删除后索引2的元素为40");

	/* 删除多个元素 */
	ret = darr_remove_n(darr, 1, 2);
	CHECK(ret == DARR_SUCCESS, "删除多个元素成功");
	CHECK(darr_length(darr) == 2, "删除后长度为2");

	/* 测试越界删除 */
	ret = darr_remove(darr, 10);
	CHECK(ret == DARR_INVALID_PARAM, "越界删除返回错误");

	darr_destroy(darr);
}

/* 测试容量管理 */
static void test_capacity(void) {
	printf("\n=== 测试: 容量管理 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);

	CHECK(darr_capacity(darr) >= 10, "初始容量>=10");

	/* 设置容量 */
	int ret = darr_set_capacity(darr, 20);
	CHECK(ret == DARR_SUCCESS, "设置容量成功");
	CHECK(darr_capacity(darr) >= 20, "容量变为>=20");

	/* 预留容量 */
	ret = darr_reserve(darr, 50);
	CHECK(ret == DARR_SUCCESS, "预留容量成功");
	CHECK(darr_capacity(darr) >= 50, "容量变为>=50");

	/* 收缩到合适大小 */
	int vals[] = {1, 2, 3};
	darr_append_n(darr, vals, 3);
	darr_shrink_to_fit(darr);
	CHECK(darr_capacity(darr) == 3, "收缩后容量等于长度");

	darr_destroy(darr);
}

/* 测试查找功能 */
static void test_find(void) {
	printf("\n=== 测试: 查找功能 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {10, 20, 30, 40, 50};
	darr_append_n(darr, vals, 5);

	/* 查找存在的元素 */
	int target = 30;
	size_t index;
	bool found = darr_find(darr, predicate_equals, &target, &index, false);
	CHECK(found == true, "找到元素30");
	CHECK(index == 2, "元素30的索引为2");

	/* 查找不存在的元素 */
	target = 99;
	found = darr_find(darr, predicate_equals, &target, &index, false);
	CHECK(found == false, "未找到元素99");

	/* 统计符合条件的元素 */
	target = 25;
	size_t count = darr_count(darr, predicate_equals, &target);
	CHECK(count == 0, "没有元素等于25");

	target = 30;
	count = darr_count(darr, predicate_equals, &target);
	CHECK(count == 1, "有1个元素等于30");

	darr_destroy(darr);
}

/* 测试排序和反转 */
static void test_sort_reverse(void) {
	printf("\n=== 测试: 排序和反转 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {5, 2, 8, 1, 9, 3};
	darr_append_n(darr, vals, 6);

	/* 排序 */
	int ret = darr_sort(darr, compare_ints, NULL, false);
	CHECK(ret == DARR_SUCCESS, "排序成功");

	/* 验证排序结果 */
	int expected[] = {1, 2, 3, 5, 8, 9};
	bool sorted_correctly = true;
	for (size_t i = 0; i < darr_length(darr); i++) {
		int *elem = (int*)darr_at(darr, i);
		if (!elem || *elem != expected[i]) {
			sorted_correctly = false;
			break;
		}
	}
	CHECK(sorted_correctly, "排序结果正确");

	/* 反转 */
	ret = darr_reverse(darr);
	CHECK(ret == DARR_SUCCESS, "反转成功");

	int expected_reversed[] = {9, 8, 5, 3, 2, 1};
	bool reversed_correctly = true;
	for (size_t i = 0; i < darr_length(darr); i++) {
		int *elem = (int*)darr_at(darr, i);
		if (!elem || *elem != expected_reversed[i]) {
			reversed_correctly = false;
			break;
		}
	}
	CHECK(reversed_correctly, "反转结果正确");

	darr_destroy(darr);
}

/* 测试克隆 */
static void test_clone(void) {
	printf("\n=== 测试: 克隆 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {10, 20, 30};
	darr_append_n(darr, vals, 3);

	darr_adt *clone = darr_clone(darr);
	CHECK(clone != NULL, "克隆成功");
	CHECK(darr_length(clone) == darr_length(darr), "克隆数组长度相同");
	CHECK(darr_capacity(clone) == darr_capacity(darr), "克隆数组容量相同");

	/* 验证元素值 */
	bool elements_match = true;
	for (size_t i = 0; i < darr_length(darr); i++) {
		int *orig = (int*)darr_at(darr, i);
		int *cloned = (int*)darr_at(clone, i);
		if (!orig || !cloned || *orig != *cloned) {
			elements_match = false;
			break;
		}
	}
	CHECK(elements_match, "克隆数组元素值相同");

	darr_destroy(darr);
	darr_destroy(clone);
}

/* 测试遍历 */
static void test_foreach(void) {
	printf("\n=== 测试: 遍历 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {1, 2, 3, 4, 5};
	darr_append_n(darr, vals, 5);

	printf("正向遍历: ");
	darr_foreach(darr, print_element, NULL, false);
	printf("\n");

	printf("反向遍历: ");
	darr_foreach(darr, print_element, NULL, true);
	printf("\n");

	CHECK(darr_length(darr) == 5, "遍历后数组长度不变");

	darr_destroy(darr);
}

/* 测试清空 */
static void test_clear(void) {
	printf("\n=== 测试: 清空 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {1, 2, 3, 4, 5};
	darr_append_n(darr, vals, 5);

	CHECK(darr_length(darr) == 5, "清空前长度为5");

	darr_clear(darr);
	CHECK(darr_length(darr) == 0, "清空后长度为0");
	CHECK(darr_is_empty(darr), "清空后数组为空");
	CHECK(darr_capacity(darr) > 0, "清空后容量保持不变");

	darr_destroy(darr);
}

/* 测试交换元素 */
static void test_swap(void) {
	printf("\n=== 测试: 交换元素 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {10, 20, 30, 40, 50};
	darr_append_n(darr, vals, 5);

	int ret = darr_swap(darr, 1, 3);
	CHECK(ret == DARR_SUCCESS, "交换元素成功");

	int *elem = (int*)darr_at(darr, 1);
	CHECK(elem != NULL && *elem == 40, "索引1的元素现在是40");

	elem = (int*)darr_at(darr, 3);
	CHECK(elem != NULL && *elem == 20, "索引3的元素现在是20");

	/* 测试越界交换 */
	ret = darr_swap(darr, 0, 10);
	CHECK(ret == DARR_INVALID_PARAM, "越界交换返回错误");

	darr_destroy(darr);
}

/* 测试 prepend */
static void test_prepend(void) {
	printf("\n=== 测试: 头部插入 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);

	int val1 = 30, val2 = 20, val3 = 10;
	darr_append(darr, &val1);
	darr_prepend(darr, &val2);
	darr_prepend(darr, &val3);

	CHECK(darr_length(darr) == 3, "长度为3");

	int *elem = (int*)darr_at(darr, 0);
	CHECK(elem != NULL && *elem == 10, "第一个元素为10");

	elem = (int*)darr_at(darr, 1);
	CHECK(elem != NULL && *elem == 20, "第二个元素为20");

	elem = (int*)darr_at(darr, 2);
	CHECK(elem != NULL && *elem == 30, "第三个元素为30");

	darr_destroy(darr);
}

/* 测试二分查找 */
static void test_binary_search(void) {
	printf("\n=== 测试: 二分查找 ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {1, 3, 5, 7, 9, 11, 13};
	darr_append_n(darr, vals, 7);

	/* 查找存在的元素 */
	int target = 7;
	size_t index;
	bool found = darr_find_binary(darr, &target, compare_ints, NULL, &index, false);
	CHECK(found == true, "二分查找到元素7");
	CHECK(index == 3, "元素7的索引为3");

	/* 查找不存在的元素 */
	target = 6;
	found = darr_find_binary(darr, &target, compare_ints, NULL, &index, false);
	CHECK(found == false, "二分查找未找到元素6");

	darr_destroy(darr);
}


/* 排序差分测试：随机（含重复）、升序、降序三种输入，分别覆盖
 * 「容量等于长度」（归并需要额外分配缓冲区）与「容量为长度三倍」
 * （归并直接使用空闲容量做乒乓缓冲）两条路径，并与 qsort 的结果逐元素比对。 */
static void test_sort_differential(void) {
	printf("\n=== 测试: 排序差分测试（对照 qsort） ===\n");

	static const size_t sizes[] = {2, 15, 16, 17, 18, 31, 32, 33, 63, 64, 65, 127, 128, 1000};
	const size_t size_count = sizeof(sizes) / sizeof(sizes[0]);
	int failures = 0;
	int checks = 0;

	for (size_t si = 0; si < size_count; ++si) {
		size_t n = sizes[si];

		int *input = malloc(n * sizeof(int));
		int *expected = malloc(n * sizeof(int));

		if (input == NULL || expected == NULL) {
			free(input);
			free(expected);
			CHECK(false, "差分测试内存分配失败");
			return;
		}

		for (int cap_mode = 0; cap_mode < 2; ++cap_mode) {
			size_t initial_cap = (cap_mode == 0) ? 0 : (3 * n);

			for (int pattern = 0; pattern < 3; ++pattern) {
				rng_seed(0x9E3779B9u ^ (unsigned int) n ^ (unsigned int) pattern);

				for (size_t i = 0; i < n; ++i) {
					if (pattern == 0) {
						/* 值域约为长度的一半，制造大量重复元素。 */
						input[i] = (int) (rng_next() % (unsigned int) (n / 2 + 1));
					} else if (pattern == 1) {
						input[i] = (int) i;
					} else {
						input[i] = (int) (n - i);
					}
				}

				memcpy(expected, input, n * sizeof(int));
				qsort(expected, n, sizeof(int), qsort_compare_ints);

				darr_adt *darr = darr_create(sizeof(int), initial_cap);
				if (darr == NULL) {
					free(input);
					free(expected);
					CHECK(false, "差分测试创建动态数组失败");
					return;
				}

				if (darr_append_n(darr, input, n) != DARR_SUCCESS) {
					failures++;
					printf("  [FAIL] n=%zu：追加元素失败\n", n);
					darr_destroy(darr);
					continue;
				}

				if (cap_mode == 0) {
					/* 取消保底容量并将容量收缩到恰好等于长度。 */
					darr_shrink_to_fit(darr);
					if (darr_capacity(darr) != n) {
						failures++;
						printf("  [FAIL] n=%zu：收缩后容量为 %zu，期望 %zu\n",
						       n, darr_capacity(darr), n);
					}
				} else if (darr_capacity(darr) < initial_cap) {
					failures++;
					printf("  [FAIL] n=%zu：容量为 %zu，期望至少 %zu\n",
					       n, darr_capacity(darr), initial_cap);
				}

				for (int desc = 0; desc < 2; ++desc) {
					/* 每次都从原始输入重新装载，保证用例互相独立。 */
					darr_clear(darr);
					if (darr_append_n(darr, input, n) != DARR_SUCCESS) {
						failures++;
						printf("  [FAIL] n=%zu：重新装载失败\n", n);
						continue;
					}
					if (cap_mode == 0) {
						darr_shrink_to_fit(darr);
					}

					darr_status_t status = darr_sort(darr, compare_ints, NULL, desc != 0);

					++checks;
					if (status != DARR_SUCCESS || darr_length(darr) != n) {
						failures++;
						printf("  [FAIL] n=%zu cap_mode=%d pattern=%d desc=%d："
						       "status=%d, len=%zu\n",
						       n, cap_mode, pattern, desc, (int) status, darr_length(darr));
						continue;
					}

					for (size_t i = 0; i < n; ++i) {
						int actual = *(const int*) darr_at_const(darr, i);
						int want = expected[desc ? (n - 1 - i) : i];

						if (actual != want) {
							failures++;
							if (failures <= 5) {
								printf("  [FAIL] n=%zu cap_mode=%d pattern=%d desc=%d："
								       "索引 %zu 为 %d，期望 %d\n",
								       n, cap_mode, pattern, desc, i, actual, want);
							}
							break;
						}
					}
				}

				darr_destroy(darr);
			}
		}

		free(input);
		free(expected);
	}

	printf("  差分用例: %d 组，失败: %d 组\n", checks, failures);
	CHECK(failures == 0, "排序结果与 qsort 一致（含 n > 16 的归并排序路径）");
}

/* 排序稳定性测试：键相同的元素，其原始出现顺序必须保持不变。 */
typedef struct {
	int key;
	int seq;
} stable_item;

static int compare_stable_items(const void *a, const void *b, void *ctx) {
	(void) ctx;
	int key_a = ((const stable_item*) a)->key;
	int key_b = ((const stable_item*) b)->key;
	return (key_a > key_b) - (key_a < key_b);
}

static void test_sort_stability(void) {
	printf("\n=== 测试: 排序稳定性 ===\n");

	enum { N = 257 };
	stable_item items[N];
	unsigned int seed = 0xC0FFEEu;
	bool all_stable = true;

	for (size_t i = 0; i < N; ++i) {
		seed = seed * 1664525u + 1013904223u;
		items[i].key = (int) (seed % 7u);
		items[i].seq = (int) i;
	}

	darr_adt *darr = darr_create(sizeof(stable_item), N);
	if (darr == NULL || darr_append_n(darr, items, N) != DARR_SUCCESS) {
		darr_destroy(darr);
		CHECK(false, "稳定性测试创建动态数组失败");
		return;
	}

	for (int desc = 0; desc < 2; ++desc) {
		if (darr_sort(darr, compare_stable_items, NULL, desc != 0) != DARR_SUCCESS) {
			all_stable = false;
			break;
		}

		for (size_t i = 1; i < N; ++i) {
			const stable_item *prev = (const stable_item*) darr_at_const(darr, i - 1);
			const stable_item *curr = (const stable_item*) darr_at_const(darr, i);

			if (prev == NULL || curr == NULL) {
				all_stable = false;
				break;
			}

			/* 主键必须保持有序（逆序排序时非递增）。 */
			if (desc ? (prev->key < curr->key) : (prev->key > curr->key)) {
				all_stable = false;
				break;
			}

			/* 主键相同时，原始序号必须递增。 */
			if (prev->key == curr->key && prev->seq > curr->seq) {
				all_stable = false;
				break;
			}
		}

		if (!all_stable) {
			break;
		}
	}

	CHECK(all_stable, "排序是稳定的（顺序与逆序）");
	darr_destroy(darr);
}

/* 第 n 个匹配元素的查找测试，重点覆盖 n = 0（表示最后一次匹配）的语义。 */
static void test_find_n(void) {
	printf("\n=== 测试: 第 n 个匹配（find_n） ===\n");

	darr_adt *darr = darr_create(sizeof(int), 10);
	int vals[] = {10, 20, 10, 30, 10};

	if (darr == NULL || darr_append_n(darr, vals, 5) != DARR_SUCCESS) {
		darr_destroy(darr);
		CHECK(false, "find_n 测试创建动态数组失败");
		return;
	}

	int target = 10;
	size_t index = (size_t) -1;

	struct {
		size_t n;
		bool backward;
		bool expect_found;
		size_t expect_index;
		const char *name;
	} cases[] = {
		{1, false, true, 0, "正向第 1 个匹配"},
		{2, false, true, 2, "正向第 2 个匹配"},
		{3, false, true, 4, "正向第 3 个匹配"},
		{4, false, false, 0, "正向第 4 个匹配不存在"},
		{0, false, true, 4, "正向 n=0 返回最后一次匹配"},
		{1, true, true, 4, "反向第 1 个匹配"},
		{2, true, true, 2, "反向第 2 个匹配"},
		{3, true, true, 0, "反向第 3 个匹配"},
		{0, true, true, 0, "反向 n=0 返回最后一次匹配"},
	};

	for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
		index = (size_t) -1;
		bool found = darr_find_n(darr, predicate_equals, &target, cases[i].n, &index,
		                         cases[i].backward);
		bool ok = (found == cases[i].expect_found) &&
		          (!found || index == cases[i].expect_index);

		CHECK(ok, cases[i].name);
		if (!ok) {
			printf("    n=%zu, backward=%d, found=%d, index=%zu，期望 found=%d, index=%zu\n",
			       cases[i].n, cases[i].backward, found, index,
			       cases[i].expect_found, cases[i].expect_index);
		}
	}

	/* 首元素不是匹配项时，反向 n=0 也不能错误地返回下标 0。 */
	target = 20;
	index = (size_t) -1;
	bool found = darr_find_n(darr, predicate_equals, &target, 0, &index, true);
	CHECK(found && index == 1, "反向 n=0（首个元素不匹配）返回唯一匹配项");

	/* n = 0 且没有任何匹配时，应返回 false。 */
	int absent = 99;
	index = (size_t) -1;
	CHECK(!darr_find_n(darr, predicate_equals, &absent, 0, &index, false),
	            "n=0 且无匹配时返回 false");

	darr_destroy(darr);
}


/*-----------------------------------------------------------------------------
 * 主函数
 *---------------------------------------------------------------------------*/
int main(void) {
	printf("========================================\n");
	printf("   Dynamic Array 单元测试（Unity）\n");
	printf("========================================\n");

	UNITY_BEGIN();
	RUN_TEST(test_create_destroy);
	RUN_TEST(test_append);
	RUN_TEST(test_insert);
	RUN_TEST(test_remove);
	RUN_TEST(test_capacity);
	RUN_TEST(test_find);
	RUN_TEST(test_sort_reverse);
	RUN_TEST(test_clone);
	RUN_TEST(test_foreach);
	RUN_TEST(test_clear);
	RUN_TEST(test_swap);
	RUN_TEST(test_prepend);
	RUN_TEST(test_binary_search);
	RUN_TEST(test_sort_differential);
	RUN_TEST(test_sort_stability);
	RUN_TEST(test_find_n);
	int unity_result = UNITY_END();

	printf("\n========================================\n");
	printf("   测试结果汇总\n");
	printf("========================================\n");
	printf("通过: %d\n", tests_passed);
	printf("失败: %d\n", tests_failed);
	printf("总计: %d\n", tests_passed + tests_failed);

	if (tests_failed == 0 && unity_result == 0) {
		printf("\n✓ 所有测试通过！\n");
		return 0;
	} else {
		printf("\n✗ 存在失败的测试！\n");
		return 1;
	}
}
