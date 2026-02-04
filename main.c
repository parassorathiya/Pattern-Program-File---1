#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STOCKS 20
#define MAX_SYMBOL_LEN 8

typedef struct {
    char symbol[MAX_SYMBOL_LEN];
    double price;
} Stock;

typedef struct {
    char symbol[MAX_SYMBOL_LEN];
    int shares;
} Holding;

typedef struct {
    Stock market[MAX_STOCKS];
    int market_count;
    Holding holdings[MAX_STOCKS];
    int holding_count;
    double cash_balance;
} ShareMarketApp;

static void to_uppercase(char *text) {
    for (; *text != '\0'; ++text) {
        *text = (char)toupper((unsigned char)*text);
    }
}

static void init_market(ShareMarketApp *app) {
    app->market_count = 6;
    app->holding_count = 0;
    app->cash_balance = 10000.0;

    strcpy(app->market[0].symbol, "ACME");
    app->market[0].price = 125.50;
    strcpy(app->market[1].symbol, "NOVA");
    app->market[1].price = 82.10;
    strcpy(app->market[2].symbol, "ORBI");
    app->market[2].price = 210.75;
    strcpy(app->market[3].symbol, "ZEN");
    app->market[3].price = 56.30;
    strcpy(app->market[4].symbol, "PULSE");
    app->market[4].price = 302.90;
    strcpy(app->market[5].symbol, "LUME");
    app->market[5].price = 44.65;
}

static int find_market_index(const ShareMarketApp *app, const char *symbol) {
    for (int i = 0; i < app->market_count; ++i) {
        if (strcmp(app->market[i].symbol, symbol) == 0) {
            return i;
        }
    }
    return -1;
}

static int find_holding_index(const ShareMarketApp *app, const char *symbol) {
    for (int i = 0; i < app->holding_count; ++i) {
        if (strcmp(app->holdings[i].symbol, symbol) == 0) {
            return i;
        }
    }
    return -1;
}

static void list_market(const ShareMarketApp *app) {
    printf("\nAvailable Stocks:\n");
    printf("-----------------\n");
    for (int i = 0; i < app->market_count; ++i) {
        printf("%d. %-6s $%.2f\n", i + 1, app->market[i].symbol, app->market[i].price);
    }
}

static void list_portfolio(const ShareMarketApp *app) {
    printf("\nYour Portfolio:\n");
    printf("----------------\n");
    if (app->holding_count == 0) {
        printf("No holdings yet.\n");
    } else {
        for (int i = 0; i < app->holding_count; ++i) {
            printf("%-6s %d shares\n", app->holdings[i].symbol, app->holdings[i].shares);
        }
    }
    printf("Cash Balance: $%.2f\n", app->cash_balance);
}

static void update_holding(ShareMarketApp *app, const char *symbol, int shares_delta) {
    int index = find_holding_index(app, symbol);
    if (index == -1) {
        if (shares_delta <= 0 || app->holding_count >= MAX_STOCKS) {
            return;
        }
        strcpy(app->holdings[app->holding_count].symbol, symbol);
        app->holdings[app->holding_count].shares = shares_delta;
        app->holding_count++;
        return;
    }
    app->holdings[index].shares += shares_delta;
    if (app->holdings[index].shares <= 0) {
        for (int i = index; i < app->holding_count - 1; ++i) {
            app->holdings[i] = app->holdings[i + 1];
        }
        app->holding_count--;
    }
}

static int read_line(char *buffer, size_t size) {
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    buffer[strcspn(buffer, "\n")] = '\0';
    return 1;
}

static int read_int(const char *prompt, int *value) {
    char buffer[64];
    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer))) {
        return 0;
    }
    char *endptr = NULL;
    long result = strtol(buffer, &endptr, 10);
    if (endptr == buffer || *endptr != '\0') {
        return 0;
    }
    *value = (int)result;
    return 1;
}

static int read_double(const char *prompt, double *value) {
    char buffer[64];
    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer))) {
        return 0;
    }
    char *endptr = NULL;
    double result = strtod(buffer, &endptr);
    if (endptr == buffer || *endptr != '\0') {
        return 0;
    }
    *value = result;
    return 1;
}

static void buy_shares(ShareMarketApp *app) {
    char symbol[MAX_SYMBOL_LEN];
    printf("Enter stock symbol to buy: ");
    if (!read_line(symbol, sizeof(symbol))) {
        return;
    }
    to_uppercase(symbol);

    int market_index = find_market_index(app, symbol);
    if (market_index == -1) {
        printf("Stock not found.\n");
        return;
    }

    int shares = 0;
    if (!read_int("Enter number of shares: ", &shares) || shares <= 0) {
        printf("Invalid share count.\n");
        return;
    }

    double cost = shares * app->market[market_index].price;
    if (cost > app->cash_balance) {
        printf("Insufficient funds. Need $%.2f but have $%.2f.\n", cost, app->cash_balance);
        return;
    }

    app->cash_balance -= cost;
    update_holding(app, symbol, shares);
    printf("Bought %d shares of %s for $%.2f.\n", shares, symbol, cost);
}

static void sell_shares(ShareMarketApp *app) {
    char symbol[MAX_SYMBOL_LEN];
    printf("Enter stock symbol to sell: ");
    if (!read_line(symbol, sizeof(symbol))) {
        return;
    }
    to_uppercase(symbol);

    int holding_index = find_holding_index(app, symbol);
    if (holding_index == -1) {
        printf("You do not own that stock.\n");
        return;
    }

    int shares = 0;
    if (!read_int("Enter number of shares: ", &shares) || shares <= 0) {
        printf("Invalid share count.\n");
        return;
    }

    if (shares > app->holdings[holding_index].shares) {
        printf("You only own %d shares.\n", app->holdings[holding_index].shares);
        return;
    }

    int market_index = find_market_index(app, symbol);
    if (market_index == -1) {
        printf("Stock not found in market.\n");
        return;
    }

    double proceeds = shares * app->market[market_index].price;
    app->cash_balance += proceeds;
    update_holding(app, symbol, -shares);
    printf("Sold %d shares of %s for $%.2f.\n", shares, symbol, proceeds);
}

static void update_price(ShareMarketApp *app) {
    char symbol[MAX_SYMBOL_LEN];
    printf("Enter stock symbol to update: ");
    if (!read_line(symbol, sizeof(symbol))) {
        return;
    }
    to_uppercase(symbol);

    int market_index = find_market_index(app, symbol);
    if (market_index == -1) {
        printf("Stock not found.\n");
        return;
    }

    double price = 0.0;
    if (!read_double("Enter new price: ", &price) || price <= 0.0) {
        printf("Invalid price.\n");
        return;
    }

    app->market[market_index].price = price;
    printf("Updated %s to $%.2f.\n", symbol, price);
}

static void show_menu(void) {
    printf("\nShare Market App\n");
    printf("----------------\n");
    printf("1. View market\n");
    printf("2. View portfolio\n");
    printf("3. Buy shares\n");
    printf("4. Sell shares\n");
    printf("5. Update stock price\n");
    printf("6. Exit\n");
}

int main(void) {
    ShareMarketApp app;
    init_market(&app);

    int choice = 0;
    while (choice != 6) {
        show_menu();
        if (!read_int("Select an option: ", &choice)) {
            printf("Please enter a valid number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                list_market(&app);
                break;
            case 2:
                list_portfolio(&app);
                break;
            case 3:
                buy_shares(&app);
                break;
            case 4:
                sell_shares(&app);
                break;
            case 5:
                update_price(&app);
                break;
            case 6:
                printf("Goodbye!\n");
                break;
            default:
                printf("Invalid option. Please try again.\n");
                break;
        }
    }

    return 0;
}
