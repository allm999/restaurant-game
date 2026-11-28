#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <windows.h> 

// ==================== 常量定义 ====================
#define MAX_NAME_LENGTH 20
#define MAX_ORDER_LENGTH 100
#define MAX_CUSTOMERS 5  // 最大同时容纳顾客数
#define MAX_INGREDIENTS 10
#define MAX_SUPPLIES 10
#define INITIAL_MONEY 100
#define DAY_TIME 120  // 每天营业时间(秒)

// ==================== 枚举类型定义 ====================
typedef enum {
    INGREDIENT_BREAD,  // 面饼
    INGREDIENT_MEAT,   // 肉
    INGREDIENT_CUCUMBER, // 黄瓜
    INGREDIENT_SAUCE,  // 沙司
    INGREDIENT_FRIES,  // 薯条
    INGREDIENT_KETCHUP, // 番茄酱
    INGREDIENT_COLA    // 可乐
} IngredientType;

typedef enum {
    SUPPLY_WRAPPER,    // 卷饼包装纸
    SUPPLY_FRIES_BOX,  // 薯条盒
    SUPPLY_COLA_CUP    // 可乐杯
} SupplyType;

typedef enum {
    STATE_MAIN_MENU,
    STATE_PLAYING,
    STATE_UPGRADE_SHOP,
    STATE_GAME_OVER
} GameState;

typedef enum {
    BURRITO_NOT_STARTED,
    BURRITO_BREAD_PLACED,
    BURRITO_ADDING_INGREDIENTS,
    BURRITO_ROLLED,
    BURRITO_WRAPPED,
    BURRITO_COMPLETE
} BurritoState;

// ==================== 结构体定义 ====================
// 库存项
typedef struct {
    char name[MAX_NAME_LENGTH];
    int quantity;
    int max_quantity;
    int price;
} InventoryItem;

// 顾客需求
typedef struct {
    int needs_burrito;        // 是否需要卷饼
    int burrito_ingredients[7]; // 卷饼的食材需求
    int needs_fries;          // 是否需要薯条
    int needs_cola;           // 是否需要可乐
    int patience;             // 耐心值(秒)
    int time_remaining;       // 剩余时间
    int is_served;            // 是否已服务
} CustomerOrder;

// 顾客
typedef struct {
    int id;
    CustomerOrder order;
    int waiting_time;         // 已等待时间
    int is_active;            // 是否活跃
} Customer;

// 卷饼制作状态
typedef struct {
    BurritoState state;
    int ingredients[7];       // 已添加的食材
    int is_rolled;
    int is_wrapped;
    int is_toasted;           // 是否烤过
} BurritoMaking;

// 小吃制作状态
typedef struct {
    int fries_state;          // 0:未开始, 1:拿了盒子, 2:添加了薯条, 3:完成
    int cola_state;           // 0:未开始, 1:拿了杯子, 2:添加了可乐, 3:完成
} SnackMaking;

// 游戏状态
typedef struct {
    GameState current_state;
    int day;
    int total_money;
    int current_money;
    int time_remaining;
    
    // 库存
    InventoryItem ingredients[7];
    InventoryItem supplies[3];
    
    // 顾客
    Customer customers[MAX_CUSTOMERS];
    int active_customers;
    
    // 制作状态
    BurritoMaking burrito_making;
    SnackMaking snack_making;
    
    // 店铺升级
    int auto_meat_cutter;    // 自动切肉机
    int golden_plate;        // 金盘子
    int shop_capacity;       // 店铺容量
    
    // 价格
    int burrito_price;
    int fries_price;
    int cola_price;
} Game;

// ==================== 函数声明 ====================
// 初始化函数
void init_game(Game *game);
void init_inventory(Game *game);
void init_prices(Game *game);

// 界面函数
void show_main_menu(Game *game);
void show_game_interface(Game *game);
void show_upgrade_shop(Game *game);

// 游戏逻辑函数
void start_new_day(Game *game);
void process_customer_arrival(Game *game);
void update_customers(Game *game);
void serve_customer(Game *game, int customer_id);

// 操作函数
void process_burrito_command(Game *game, char command);
void process_snack_command(Game *game, char command);
void process_inventory_command(Game *game, char command);
void restock_ingredient(Game *game, int ingredient_type);
void restock_supply(Game *game, int supply_type);

// 工具函数
void clear_screen();
void print_centered(const char *text, int width);
void print_inventory(Game *game);
void print_customers(Game *game);
int get_random(int min, int max);

// ==================== 函数实现 ====================

// 初始化游戏
void init_game(Game *game) {
    game->current_state = STATE_MAIN_MENU;
    game->day = 1;
    game->total_money = INITIAL_MONEY;
    game->current_money = 0;
    game->time_remaining = DAY_TIME;
    game->active_customers = 0;
    
    // 初始化店铺升级
    game->auto_meat_cutter = 0;
    game->golden_plate = 0;
    game->shop_capacity = 1;  // 基础容量为1
    
    // 初始化制作状态
    memset(&game->burrito_making, 0, sizeof(BurritoMaking));
    memset(&game->snack_making, 0, sizeof(SnackMaking));
    
    // 初始化顾客
    for (int i = 0; i < MAX_CUSTOMERS; i++) {
        game->customers[i].is_active = 0;
    }
    
    // 初始化库存和价格
    init_inventory(game);
    init_prices(game);
}

// 初始化库存
void init_inventory(Game *game) {
    // 初始化食材
    strcpy(game->ingredients[INGREDIENT_BREAD].name, "面饼");
    game->ingredients[INGREDIENT_BREAD].quantity = 10;
    game->ingredients[INGREDIENT_BREAD].max_quantity = 20;
    game->ingredients[INGREDIENT_BREAD].price = 2;
    
    strcpy(game->ingredients[INGREDIENT_MEAT].name, "肉");
    game->ingredients[INGREDIENT_MEAT].quantity = 10;
    game->ingredients[INGREDIENT_MEAT].max_quantity = 20;
    game->ingredients[INGREDIENT_MEAT].price = 5;
    
    strcpy(game->ingredients[INGREDIENT_CUCUMBER].name, "黄瓜");
    game->ingredients[INGREDIENT_CUCUMBER].quantity = 10;
    game->ingredients[INGREDIENT_CUCUMBER].max_quantity = 20;
    game->ingredients[INGREDIENT_CUCUMBER].price = 1;
    
    strcpy(game->ingredients[INGREDIENT_SAUCE].name, "沙司");
    game->ingredients[INGREDIENT_SAUCE].quantity = 10;
    game->ingredients[INGREDIENT_SAUCE].max_quantity = 20;
    game->ingredients[INGREDIENT_SAUCE].price = 1;
    
    strcpy(game->ingredients[INGREDIENT_FRIES].name, "薯条");
    game->ingredients[INGREDIENT_FRIES].quantity = 10;
    game->ingredients[INGREDIENT_FRIES].max_quantity = 20;
    game->ingredients[INGREDIENT_FRIES].price = 3;
    
    strcpy(game->ingredients[INGREDIENT_KETCHUP].name, "番茄酱");
    game->ingredients[INGREDIENT_KETCHUP].quantity = 10;
    game->ingredients[INGREDIENT_KETCHUP].max_quantity = 20;
    game->ingredients[INGREDIENT_KETCHUP].price = 1;
    
    strcpy(game->ingredients[INGREDIENT_COLA].name, "可乐");
    game->ingredients[INGREDIENT_COLA].quantity = 10;
    game->ingredients[INGREDIENT_COLA].max_quantity = 20;
    game->ingredients[INGREDIENT_COLA].price = 2;
    
    // 初始化耗材
    strcpy(game->supplies[SUPPLY_WRAPPER].name, "包装纸");
    game->supplies[SUPPLY_WRAPPER].quantity = 10;
    game->supplies[SUPPLY_WRAPPER].max_quantity = 20;
    game->supplies[SUPPLY_WRAPPER].price = 1;
    
    strcpy(game->supplies[SUPPLY_FRIES_BOX].name, "薯条盒");
    game->supplies[SUPPLY_FRIES_BOX].quantity = 10;
    game->supplies[SUPPLY_FRIES_BOX].max_quantity = 20;
    game->supplies[SUPPLY_FRIES_BOX].price = 1;
    
    strcpy(game->supplies[SUPPLY_COLA_CUP].name, "可乐杯");
    game->supplies[SUPPLY_COLA_CUP].quantity = 10;
    game->supplies[SUPPLY_COLA_CUP].max_quantity = 20;
    game->supplies[SUPPLY_COLA_CUP].price = 1;
}

// 初始化价格
void init_prices(Game *game) {
    game->burrito_price = 20;
    game->fries_price = 10;
    game->cola_price = 5;
}

// 显示主菜单
void show_main_menu(Game *game) {
    clear_screen();
    printf("========================================\n");
    printf("          沙威玛传奇游戏\n");
    printf("========================================\n");
    printf("当前天数: %d\n", game->day);
    printf("累计金币: %d\n", game->total_money);
    printf("店铺升级: ");
    if (game->auto_meat_cutter) printf("自动切肉机 ");
    if (game->golden_plate) printf("金盘子 ");
    if (game->shop_capacity > 1) printf("扩充店面(%d人) ", game->shop_capacity);
    if (!game->auto_meat_cutter && !game->golden_plate && game->shop_capacity == 1) printf("无");
    printf("\n");
    printf("----------------------------------------\n");
    printf("1. 开始新的一天\n");
    printf("2. 升级店铺\n");
    printf("3. 退出游戏\n");
    printf("----------------------------------------\n");
    printf("请输入选项: ");
}

// 显示游戏界面
void show_game_interface(Game *game) {
    clear_screen();
    printf("========================================\n");
    printf("第 %d 天 | 时间: %ds | 金币: %d\n", 
           game->day, game->time_remaining, game->current_money);
    printf("卷饼%d金币/个 | 可乐%d金币/杯 | 薯条%d金币/份\n",
           game->burrito_price, game->cola_price, game->fries_price);
    printf("----------------------------------------\n");
    
    // 显示顾客订单
    printf("顾客订单:\n");
    print_customers(game);
    printf("----------------------------------------\n");
    
    // 显示制作台状态
    printf("【卷饼台】");
    switch (game->burrito_making.state) {
        case BURRITO_NOT_STARTED: printf("空"); break;
        case BURRITO_BREAD_PLACED: printf("已放饼"); break;
        case BURRITO_ADDING_INGREDIENTS: printf("添加配料中"); break;
        case BURRITO_ROLLED: printf("已卷起"); break;
        case BURRITO_WRAPPED: printf("已包装"); break;
        case BURRITO_COMPLETE: printf("完成"); break;
    }
    printf("\n");
    
    printf("【小吃台】");
    printf("薯条:");
    switch (game->snack_making.fries_state) {
        case 0: printf("空"); break;
        case 1: printf("有盒"); break;
        case 2: printf("有薯条"); break;
        case 3: printf("完成"); break;
    }
    printf(" | 可乐:");
    switch (game->snack_making.cola_state) {
        case 0: printf("空"); break;
        case 1: printf("有杯"); break;
        case 2: printf("有可乐"); break;
        case 3: printf("完成"); break;
    }
    printf("\n");
    printf("----------------------------------------\n");
    
    // 显示库存
    print_inventory(game);
    printf("----------------------------------------\n");
    
    // 显示操作指令
    printf("指令帮助:\n");
    printf("卷饼制作: [1]放饼 [2]加肉 [3]加黄瓜 [4]加沙司 [5]加薯条 [6]加番茄酱\n");
    printf("          [7]卷饼 [8]包装 [9]给顾客\n");
    printf("小吃制作: [a]拿薯条盒 [s]装薯条 [d]给顾客(薯条)\n");
    printf("          [f]拿可乐杯 [g]接可乐 [h]给顾客(可乐)\n");
    printf("库存管理: [z]补面饼 [x]补肉 [c]补黄瓜 [v]补沙司\n");
    printf("          [b]补薯条 [n]补番茄酱 [m]补可乐\n");
    printf("          [q]补包装纸 [w]补薯条盒 [e]补可乐杯\n");
    printf("其他:     [0]返回主菜单\n");
    printf("----------------------------------------\n");
    printf("请输入指令: ");
}

// 显示升级店铺界面
void show_upgrade_shop(Game *game) {
    clear_screen();
    printf("========================================\n");
    printf("            升级店铺\n");
    printf("========================================\n");
    printf("当前金币: %d\n", game->total_money);
    printf("----------------------------------------\n");
    printf("1. 自动切肉机 - 100金币\n");
    printf("   (购买后，肉的库存为0后自动恢复满库存)\n");
    printf("2. 金盘子 - 150金币\n");
    printf("   (购买后，卷饼的价值增加)\n");
    printf("3. 扩充店面 - 200金币\n");
    printf("   (购买后，店铺可以同时容纳更多顾客)\n");
    printf("4. 返回主菜单\n");
    printf("----------------------------------------\n");
    printf("请输入选项: ");
}

// 开始新的一天
void start_new_day(Game *game) {
    game->current_state = STATE_PLAYING;
    game->current_money = 0;
    game->time_remaining = DAY_TIME;
    game->active_customers = 0;
    
    // 重置制作状态
    memset(&game->burrito_making, 0, sizeof(BurritoMaking));
    memset(&game->snack_making, 0, sizeof(SnackMaking));
    
    // 生成第一个顾客
    process_customer_arrival(game);
}

// 处理新顾客到来
void process_customer_arrival(Game *game) {
    if (game->active_customers >= game->shop_capacity) {
        return;
    }
    
    // 查找空闲位置
    for (int i = 0; i < game->shop_capacity; i++) {
        if (!game->customers[i].is_active) {
            // 创建新顾客
            game->customers[i].id = i + 1;
            game->customers[i].is_active = 1;
            game->customers[i].waiting_time = 0;
            
            // 生成随机需求
            CustomerOrder *order = &game->customers[i].order;
            memset(order, 0, sizeof(CustomerOrder));
            
            // 随机决定需要什么
            order->needs_burrito = get_random(0, 1);
            order->needs_fries = get_random(0, 1);
            order->needs_cola = get_random(0, 1);
            
            // 至少需要一种
            if (!order->needs_burrito && !order->needs_fries && !order->needs_cola) {
                order->needs_burrito = 1;
            }
            
            // 如果需要卷饼，随机选择配料
            if (order->needs_burrito) {
                for (int j = 0; j < 5; j++) {  // 5种可选配料
                    order->burrito_ingredients[j] = get_random(0, 1);
                }
                // 至少选择一种配料
                int has_ingredient = 0;
                for (int j = 0; j < 5; j++) {
                    if (order->burrito_ingredients[j]) has_ingredient = 1;
                }
                if (!has_ingredient) {
                    order->burrito_ingredients[get_random(0, 4)] = 1;
                }
            }
            
            // 设置耐心值
            order->patience = get_random(30, 60);
            order->time_remaining = order->patience;
            order->is_served = 0;
            
            game->active_customers++;
            printf("提示: 新顾客来了!\n");
            Sleep(1000);
            break;
        }
    }
}

// 更新顾客状态
void update_customers(Game *game) {
    for (int i = 0; i < game->shop_capacity; i++) {
        if (game->customers[i].is_active) {
            game->customers[i].waiting_time++;
            game->customers[i].order.time_remaining--;
            
            // 如果耐心耗尽
            if (game->customers[i].order.time_remaining <= 0) {
                printf("顾客%d耐心耗尽，离开了!\n", game->customers[i].id);
                game->customers[i].is_active = 0;
                game->active_customers--;
                
                // 如果有自动切肉机且肉用完了，自动补充
                if (game->auto_meat_cutter && game->ingredients[INGREDIENT_MEAT].quantity == 0) {
                    game->ingredients[INGREDIENT_MEAT].quantity = game->ingredients[INGREDIENT_MEAT].max_quantity;
                    printf("自动切肉机已补充肉库存!\n");
                }
            }
        }
    }
}

// 服务顾客
void serve_customer(Game *game, int customer_id) {
    if (customer_id < 1 || customer_id > game->shop_capacity) return;
    if (!game->customers[customer_id-1].is_active) return;
    
    Customer *customer = &game->customers[customer_id-1];
    CustomerOrder *order = &customer->order;
    
    int earned_money = 0;
    
    // 检查卷饼
    if (order->needs_burrito && game->burrito_making.state == BURRITO_COMPLETE) {
        // 检查配料是否正确
        int correct = 1;
        for (int i = 0; i < 5; i++) {
            if (order->burrito_ingredients[i] != game->burrito_making.ingredients[i]) {
                correct = 0;
                break;
            }
        }
        
        if (correct) {
            earned_money += game->burrito_price;
            order->needs_burrito = 0;
            printf("成功卖出卷饼! +%d金币\n", game->burrito_price);
        } else {
            printf("卷饼配料错误，顾客拒收!\n");
        }
        
        // 重置卷饼制作状态
        memset(&game->burrito_making, 0, sizeof(BurritoMaking));
    }
    
    // 检查薯条
    if (order->needs_fries && game->snack_making.fries_state == 3) {
        earned_money += game->fries_price;
        order->needs_fries = 0;
        game->snack_making.fries_state = 0;
        printf("成功卖出薯条! +%d金币\n", game->fries_price);
    }
    
    // 检查可乐
    if (order->needs_cola && game->snack_making.cola_state == 3) {
        earned_money += game->cola_price;
        order->needs_cola = 0;
        game->snack_making.cola_state = 0;
        printf("成功卖出可乐! +%d金币\n", game->cola_price);
    }
    
    // 更新金币
    game->current_money += earned_money;
    game->total_money += earned_money;
    
    // 检查是否完成所有需求
    if (!order->needs_burrito && !order->needs_fries && !order->needs_cola) {
        printf("顾客%d的所有需求已满足!\n", customer_id);
        customer->is_active = 0;
        game->active_customers--;
        order->is_served = 1;
    }
}

// 处理卷饼制作命令
void process_burrito_command(Game *game, char command) {
    switch (command) {
        case '1': // 放饼
            if (game->burrito_making.state == BURRITO_NOT_STARTED) {
                if (game->ingredients[INGREDIENT_BREAD].quantity > 0) {
                    game->burrito_making.state = BURRITO_BREAD_PLACED;
                    game->ingredients[INGREDIENT_BREAD].quantity--;
                    printf("已放置面饼\n");
                } else {
                    printf("面饼库存不足!\n");
                }
            } else {
                printf("当前不能放置面饼!\n");
            }
            break;
            
        case '2': // 加肉
        case '3': // 加黄瓜
        case '4': // 加沙司
        case '5': // 加薯条
        case '6': // 加番茄酱
            if (game->burrito_making.state == BURRITO_BREAD_PLACED || 
                game->burrito_making.state == BURRITO_ADDING_INGREDIENTS) {
                int ingredient_index = command - '2'; // 2->0, 3->1, 4->2, 5->3, 6->4
                IngredientType ingredient_type = INGREDIENT_MEAT + ingredient_index;
                
                if (game->ingredients[ingredient_type].quantity > 0) {
                    game->burrito_making.ingredients[ingredient_index] = 1;
                    game->ingredients[ingredient_type].quantity--;
                    game->burrito_making.state = BURRITO_ADDING_INGREDIENTS;
                    printf("已添加%s\n", game->ingredients[ingredient_type].name);
                } else {
                    printf("%s库存不足!\n", game->ingredients[ingredient_type].name);
                }
            } else {
                printf("请先放置面饼!\n");
            }
            break;
            
        case '7': // 卷饼
            if (game->burrito_making.state == BURRITO_ADDING_INGREDIENTS) {
                game->burrito_making.state = BURRITO_ROLLED;
                game->burrito_making.is_rolled = 1;
                printf("卷饼已卷起\n");
            } else {
                printf("当前不能卷饼!\n");
            }
            break;
            
        case '8': // 包装
            if (game->burrito_making.state == BURRITO_ROLLED) {
                if (game->supplies[SUPPLY_WRAPPER].quantity > 0) {
                    game->burrito_making.state = BURRITO_WRAPPED;
                    game->burrito_making.is_wrapped = 1;
                    game->supplies[SUPPLY_WRAPPER].quantity--;
                    printf("卷饼已包装\n");
                } else {
                    printf("包装纸库存不足!\n");
                }
            } else {
                printf("请先卷起卷饼!\n");
            }
            break;
            
        case '9': // 给顾客
            if (game->burrito_making.state == BURRITO_WRAPPED) {
                game->burrito_making.state = BURRITO_COMPLETE;
                printf("卷饼制作完成，准备给顾客\n");
            } else {
                printf("卷饼尚未完成!\n");
            }
            break;
    }
}

// 处理小吃制作命令
void process_snack_command(Game *game, char command) {
    switch (command) {
        case 'a': // 拿薯条盒
            if (game->snack_making.fries_state == 0) {
                if (game->supplies[SUPPLY_FRIES_BOX].quantity > 0) {
                    game->snack_making.fries_state = 1;
                    game->supplies[SUPPLY_FRIES_BOX].quantity--;
                    printf("已拿薯条盒\n");
                } else {
                    printf("薯条盒库存不足!\n");
                }
            }
            break;
            
        case 's': // 装薯条
            if (game->snack_making.fries_state == 1) {
                if (game->ingredients[INGREDIENT_FRIES].quantity > 0) {
                    game->snack_making.fries_state = 2;
                    game->ingredients[INGREDIENT_FRIES].quantity--;
                    printf("已装薯条\n");
                } else {
                    printf("薯条库存不足!\n");
                }
            } else {
                printf("请先拿薯条盒!\n");
            }
            break;
            
        case 'd': // 给顾客(薯条)
            if (game->snack_making.fries_state == 2) {
                game->snack_making.fries_state = 3;
                printf("薯条准备完成\n");
            } else {
                printf("薯条尚未完成!\n");
            }
            break;
            
        case 'f': // 拿可乐杯
            if (game->snack_making.cola_state == 0) {
                if (game->supplies[SUPPLY_COLA_CUP].quantity > 0) {
                    game->snack_making.cola_state = 1;
                    game->supplies[SUPPLY_COLA_CUP].quantity--;
                    printf("已拿可乐杯\n");
                } else {
                    printf("可乐杯库存不足!\n");
                }
            }
            break;
            
        case 'g': // 接可乐
            if (game->snack_making.cola_state == 1) {
                if (game->ingredients[INGREDIENT_COLA].quantity > 0) {
                    game->snack_making.cola_state = 2;
                    game->ingredients[INGREDIENT_COLA].quantity--;
                    printf("已接可乐\n");
                } else {
                    printf("可乐库存不足!\n");
                }
            } else {
                printf("请先拿可乐杯!\n");
            }
            break;
            
        case 'h': // 给顾客(可乐)
            if (game->snack_making.cola_state == 2) {
                game->snack_making.cola_state = 3;
                printf("可乐准备完成\n");
            } else {
                printf("可乐尚未完成!\n");
            }
            break;
    }
}

// 处理库存管理命令
void process_inventory_command(Game *game, char command) {
    switch (command) {
        case 'z': restock_ingredient(game, INGREDIENT_BREAD); break;
        case 'x': restock_ingredient(game, INGREDIENT_MEAT); break;
        case 'c': restock_ingredient(game, INGREDIENT_CUCUMBER); break;
        case 'v': restock_ingredient(game, INGREDIENT_SAUCE); break;
        case 'b': restock_ingredient(game, INGREDIENT_FRIES); break;
        case 'n': restock_ingredient(game, INGREDIENT_KETCHUP); break;
        case 'm': restock_ingredient(game, INGREDIENT_COLA); break;
        case 'q': restock_supply(game, SUPPLY_WRAPPER); break;
        case 'w': restock_supply(game, SUPPLY_FRIES_BOX); break;
        case 'e': restock_supply(game, SUPPLY_COLA_CUP); break;
    }
}

// 补充食材
void restock_ingredient(Game *game, int ingredient_type) {
    InventoryItem *item = &game->ingredients[ingredient_type];
    
    // 计算需要补充的数量和花费
    int needed = item->max_quantity - item->quantity;
    int cost = needed * item->price;
    
    if (needed <= 0) {
        printf("%s库存已满!\n", item->name);
        return;
    }
    
    if (game->total_money >= cost) {
        item->quantity = item->max_quantity;
        game->total_money -= cost;
        printf("已补充%s，花费%d金币\n", item->name, cost);
    } else {
        printf("金币不足! 需要%d金币，但只有%d金币\n", cost, game->total_money);
    }
}

// 补充耗材
void restock_supply(Game *game, int supply_type) {
    InventoryItem *item = &game->supplies[supply_type];
    
    int needed = item->max_quantity - item->quantity;
    int cost = needed * item->price;
    
    if (needed <= 0) {
        printf("%s库存已满!\n", item->name);
        return;
    }
    
    if (game->total_money >= cost) {
        item->quantity = item->max_quantity;
        game->total_money -= cost;
        printf("已补充%s，花费%d金币\n", item->name, cost);
    } else {
        printf("金币不足!\n");
    }
}

// 清屏函数
void clear_screen() {
    system("cls");  // Windows系统
}

// 打印库存
void print_inventory(Game *game) {
    printf("库存状态:\n");
    printf("【主料】");
    printf("饼:%d 肉:%d\n", 
           game->ingredients[INGREDIENT_BREAD].quantity,
           game->ingredients[INGREDIENT_MEAT].quantity);
    
    printf("【配料】");
    printf("黄瓜:%d 沙司:%d 番茄酱:%d 薯条:%d\n",
           game->ingredients[INGREDIENT_CUCUMBER].quantity,
           game->ingredients[INGREDIENT_SAUCE].quantity,
           game->ingredients[INGREDIENT_KETCHUP].quantity,
           game->ingredients[INGREDIENT_FRIES].quantity);
    
    printf("【饮料】");
    printf("可乐:%d\n", game->ingredients[INGREDIENT_COLA].quantity);
    
    printf("【耗材】");
    printf("包装纸:%d 薯条盒:%d 可乐杯:%d\n",
           game->supplies[SUPPLY_WRAPPER].quantity,
           game->supplies[SUPPLY_FRIES_BOX].quantity,
           game->supplies[SUPPLY_COLA_CUP].quantity);
}

// 打印顾客信息
void print_customers(Game *game) {
    for (int i = 0; i < game->shop_capacity; i++) {
        if (game->customers[i].is_active) {
            Customer *c = &game->customers[i];
            printf("顾客%d (耐心:%ds): ", c->id, c->order.time_remaining);
            
            int has_need = 0;
            if (c->order.needs_burrito) {
                printf("卷饼[");
                char *ing_names[] = {"肉", "黄瓜", "沙司", "薯条", "番茄酱"};
                int first = 1;
                for (int j = 0; j < 5; j++) {
                    if (c->order.burrito_ingredients[j]) {
                        if (!first) printf(",");
                        printf("%s", ing_names[j]);
                        first = 0;
                    }
                }
                printf("] ");
                has_need = 1;
            }
            
            if (c->order.needs_fries) {
                printf("薯条 ");
                has_need = 1;
            }
            
            if (c->order.needs_cola) {
                printf("可乐 ");
                has_need = 1;
            }
            
            if (!has_need) {
                printf("(无需求)");
            }
            printf("\n");
        }
    }
    
    if (game->active_customers == 0) {
        printf("暂无顾客\n");
    }
}

// 获取随机数
int get_random(int min, int max) {
    static int initialized = 0;
    if (!initialized) {
        srand(time(NULL));
        initialized = 1;
    }
    return min + rand() % (max - min + 1);
}

// 升级店铺
void upgrade_shop(Game *game, int choice) {
    switch (choice) {
        case 1: // 自动切肉机
            if (game->total_money >= 100 && !game->auto_meat_cutter) {
                game->total_money -= 100;
                game->auto_meat_cutter = 1;
                printf("成功购买自动切肉机!\n");
            } else if (game->auto_meat_cutter) {
                printf("已拥有自动切肉机!\n");
            } else {
                printf("金币不足!\n");
            }
            break;
            
        case 2: // 金盘子
            if (game->total_money >= 150 && !game->golden_plate) {
                game->total_money -= 150;
                game->golden_plate = 1;
                game->burrito_price += 10; // 卷饼价值增加
                printf("成功购买金盘子! 卷饼价值+10\n");
            } else if (game->golden_plate) {
                printf("已拥有金盘子!\n");
            } else {
                printf("金币不足!\n");
            }
            break;
            
        case 3: // 扩充店面
            if (game->total_money >= 200 && game->shop_capacity < MAX_CUSTOMERS) {
                game->total_money -= 200;
                game->shop_capacity++;
                printf("成功扩充店面! 现在可容纳%d位顾客\n", game->shop_capacity);
            } else if (game->shop_capacity >= MAX_CUSTOMERS) {
                printf("店面已扩到最大!\n");
            } else {
                printf("金币不足!\n");
            }
            break;
    }
    Sleep(1500);
}

// 主函数
int main() {
    Game game;
    init_game(&game);
    
    while (1) {
        switch (game.current_state) {
            case STATE_MAIN_MENU: {
                show_main_menu(&game);
                char choice;
                scanf(" %c", &choice);
                
                switch (choice) {
                    case '1':
                        start_new_day(&game);
                        break;
                    case '2':
                        game.current_state = STATE_UPGRADE_SHOP;
                        break;
                    case '3':
                        printf("感谢游玩沙威玛传奇!\n");
                        return 0;
                    default:
                        printf("无效选项!\n");
                        Sleep(1000);
                }
                break;
            }
            
            case STATE_PLAYING: {
                // 显示游戏界面
                show_game_interface(&game);
                
                // 获取玩家输入
                char command;
                scanf(" %c", &command);
                
                // 处理命令
                if (command == '0') {
                    // 返回主菜单
                    game.current_state = STATE_MAIN_MENU;
                    game.day++;
                } else if (command >= '1' && command <= '9') {
                    // 卷饼制作命令
                    process_burrito_command(&game, command);
                } else if ((command >= 'a' && command <= 'h') || command == 's') {
                    // 小吃制作命令
                    process_snack_command(&game, command);
                } else if ((command >= 'z' && command <= 'e') || 
                          command == 'q' || command == 'w' || command == 'e') {
                    // 库存管理命令
                    process_inventory_command(&game, command);
                } else {
                    printf("无效指令!\n");
                }
                
                // 更新游戏状态
                if (game.current_state == STATE_PLAYING) {
                    // 更新时间
                    game.time_remaining--;
                    
                    // 更新顾客
                    update_customers(&game);
                    
                    // 随机生成新顾客
                    if (get_random(1, 10) <= 3) { // 30%概率
                        process_customer_arrival(&game);
                    }
                    
                    // 检查游戏结束条件
                    if (game.time_remaining <= 0) {
                        printf("今天的营业时间结束了!\n");
                        printf("今天赚了%d金币\n", game.current_money);
                        Sleep(2000);
                        game.current_state = STATE_MAIN_MENU;
                        game.day++;
                    }
                    
                    // 检查是否服务顾客
                    if (game.burrito_making.state == BURRITO_COMPLETE || 
                        game.snack_making.fries_state == 3 || 
                        game.snack_making.cola_state == 3) {
                        printf("请输入顾客编号(1-%d)进行服务: ", game.shop_capacity);
                        int customer_id;
                        scanf("%d", &customer_id);
                        serve_customer(&game, customer_id);
                    }
                    
                    Sleep(500); // 稍微延迟，让玩家能看清信息
                }
                break;
            }
            
            case STATE_UPGRADE_SHOP: {
                show_upgrade_shop(&game);
                char choice;
                scanf(" %c", &choice);
                
                if (choice == '4') {
                    game.current_state = STATE_MAIN_MENU;
                } else if (choice >= '1' && choice <= '3') {
                    upgrade_shop(&game, choice - '0');
                } else {
                    printf("无效选项!\n");
                    Sleep(1000);
                }
                break;
            }
            
            case STATE_GAME_OVER:
                printf("游戏结束!\n");
                return 0;
        }
    }
    
    return 0;
}

