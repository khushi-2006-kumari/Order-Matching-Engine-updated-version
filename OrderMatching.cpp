#include <bits/stdc++.h>
#include <thread>
#include <mutex>
using namespace std;

enum class Side { BUY, SELL };

struct Order {
    int id;
    Side side;
    double price;
    int qty;
    long long timestamp;
};

class MatchingEngine {
private:
    map<double, queue<Order>, greater<double>> buyBook;
    map<double, queue<Order>> sellBook;
    unordered_map<int, pair<Side, double>> orderLocation;

    long long timeCounter = 0;
    int tradeCount = 0;

    mutex bookMutex; // NEW: protects buyBook, sellBook, orderLocation from race conditions

    void logTrade(const Order &buy, const Order &sell, int qty, double price) {
        tradeCount++;
        cout << "TRADE #" << tradeCount
             << " | BuyID=" << buy.id
             << " SellID=" << sell.id
             << " | Qty=" << qty
             << " | Price=" << fixed << setprecision(2) << price
             << endl;
    }

public:
    void addOrder(int id, Side side, double price, int qty) {
        lock_guard<mutex> lock(bookMutex); // NEW: locks before touching shared books, auto-unlocks when function ends

        Order order{id, side, price, qty, timeCounter++};

        if (side == Side::BUY) {
            matchBuy(order);
        } else {
            matchSell(order);
        }
    }

    void matchBuy(Order order) {
        while (order.qty > 0 && !sellBook.empty()) {
            auto bestSellIt = sellBook.begin();
            double sellPrice = bestSellIt->first;
            if (sellPrice > order.price) break;

            queue<Order> &q = bestSellIt->second;
            while (order.qty > 0 && !q.empty()) {
                Order &sellOrder = q.front();
                int tradedQty = min(order.qty, sellOrder.qty);
                logTrade(order, sellOrder, tradedQty, sellPrice);
                order.qty -= tradedQty;
                sellOrder.qty -= tradedQty;
                if (sellOrder.qty == 0) {
                    orderLocation.erase(sellOrder.id);
                    q.pop();
                }
            }
            if (q.empty()) sellBook.erase(bestSellIt);
        }
        if (order.qty > 0) {
            buyBook[order.price].push(order);
            orderLocation[order.id] = {Side::BUY, order.price};
        }
    }

    void matchSell(Order order) {
        while (order.qty > 0 && !buyBook.empty()) {
            auto bestBuyIt = buyBook.begin();
            double buyPrice = bestBuyIt->first;
            if (buyPrice < order.price) break;

            queue<Order> &q = bestBuyIt->second;
            while (order.qty > 0 && !q.empty()) {
                Order &buyOrder = q.front();
                int tradedQty = min(order.qty, buyOrder.qty);
                logTrade(buyOrder, order, tradedQty, buyPrice);
                order.qty -= tradedQty;
                buyOrder.qty -= tradedQty;
                if (buyOrder.qty == 0) {
                    orderLocation.erase(buyOrder.id);
                    q.pop();
                }
            }
            if (q.empty()) buyBook.erase(bestBuyIt);
        }
        if (order.qty > 0) {
            sellBook[order.price].push(order);
            orderLocation[order.id] = {Side::SELL, order.price};
        }
    }

    bool cancelOrder(int id) {
        lock_guard<mutex> lock(bookMutex); // NEW: same lock protects cancellation too

        auto it = orderLocation.find(id);
        if (it == orderLocation.end()) {
            cout << "Cancel failed: Order " << id << " not found.\n";
            return false;
        }

        Side side = it->second.first;
        double price = it->second.second;

        if (side == Side::BUY) {
            auto &q = buyBook[price];
            queue<Order> temp;
            while (!q.empty()) {
                if (q.front().id != id) temp.push(q.front());
                q.pop();
            }
            q = temp;
            if (q.empty()) buyBook.erase(price);
        } else {
            auto &q = sellBook[price];
            queue<Order> temp;
            while (!q.empty()) {
                if (q.front().id != id) temp.push(q.front());
                q.pop();
            }
            q = temp;
            if (q.empty()) sellBook.erase(price);
        }

        orderLocation.erase(it);
        cout << "Order " << id << " cancelled.\n";
        return true;
    }

    void printBook() {
        lock_guard<mutex> lock(bookMutex); // NEW: also lock when reading, so a thread can't read mid-write

        cout << "\n----- ORDER BOOK -----\n";
        cout << "SELL SIDE (low to high):\n";
        for (auto it = sellBook.begin(); it != sellBook.end(); ++it) {
            double price = it->first;
            queue<Order> temp = it->second;
            int totalQty = 0;
            while (!temp.empty()) { totalQty += temp.front().qty; temp.pop(); }
            cout << "  Price " << fixed << setprecision(2) << price
                 << " | Qty " << totalQty << "\n";
        }

        cout << "BUY SIDE (high to low):\n";
        for (auto it = buyBook.begin(); it != buyBook.end(); ++it) {
            double price = it->first;
            queue<Order> temp = it->second;
            int totalQty = 0;
            while (!temp.empty()) { totalQty += temp.front().qty; temp.pop(); }
            cout << "  Price " << fixed << setprecision(2) << price
                 << " | Qty " << totalQty << "\n";
        }
        cout << "-----------------------\n\n";
    }
};

// NEW: simulates a "client" submitting orders from a separate thread
void clientSubmitOrders(MatchingEngine &engine, vector<tuple<int, Side, double, int>> orders) {
    for (auto &[id, side, price, qty] : orders) {
        engine.addOrder(id, side, price, qty);
    }
}

int main() {
    MatchingEngine engine;

    // NEW: split orders across 3 "clients", each running on its own thread
    vector<tuple<int, Side, double, int>> client1Orders = {
        {1, Side::SELL, 101.5, 50},
        {4, Side::BUY, 101.0, 40}
    };
    vector<tuple<int, Side, double, int>> client2Orders = {
        {2, Side::SELL, 100.0, 30},
        {5, Side::SELL, 99.0, 60}
    };
    vector<tuple<int, Side, double, int>> client3Orders = {
        {3, Side::BUY, 99.0, 20}
    };

    thread t1(clientSubmitOrders, ref(engine), client1Orders);
    thread t2(clientSubmitOrders, ref(engine), client2Orders);
    thread t3(clientSubmitOrders, ref(engine), client3Orders);

    t1.join(); // NEW: wait for each thread to finish before moving on
    t2.join();
    t3.join();

    engine.printBook();

    return 0;
}