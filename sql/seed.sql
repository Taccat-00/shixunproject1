-- ============================================
-- TakeAwayPlatform 测试种子数据
-- 创建时间: 2026-07-08
-- ============================================

USE TakeAwayDatabase;

-- 插入用户（密码使用占位哈希值）
INSERT INTO user (username, password_hash, phone, role, status) VALUES
('admin', '$2b$12$placeholder_admin_hash', '13800000000', 2, 1),
('merchant1', '$2b$12$placeholder_merchant_hash', '13800000001', 1, 1),
('user1', '$2b$12$placeholder_user_hash', '13800000002', 0, 1);

-- 插入商家
INSERT INTO merchant (id, user_id, shop_name, status) VALUES
(1, 2, '美味餐厅', 1);

-- 插入分类
INSERT INTO category (id, name, sort) VALUES
(1, '热销推荐', 1),
(2, '主食', 2),
(3, '饮品', 3),
(4, '小吃', 4);

-- 插入菜品
INSERT INTO product (merchant_id, category_id, name, price, stock, status) VALUES
(1, 1, '宫保鸡丁', 2500, 100, 1),
(1, 1, '鱼香肉丝', 2200, 80, 1),
(1, 2, '米饭', 200, 200, 1),
(1, 3, '可乐', 500, 300, 1),
(1, 4, '薯条', 800, 150, 1);

-- 插入地址
INSERT INTO address (user_id, contact, phone, detail, is_default) VALUES
(3, '张三', '13800000002', '华中师范大学南湖校区', 1);
