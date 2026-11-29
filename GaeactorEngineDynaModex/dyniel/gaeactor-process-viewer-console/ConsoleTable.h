#ifndef CONSOLETABLE_CONSOLETABLE_H
#define CONSOLETABLE_CONSOLETABLE_H

#include <string>
#include <vector>
#ifdef defined(Q_OS_LINUX)

#include <ncurses.h>
// å®ä¹çªå£ç»æä½
struct Window {
    WINDOW *win;
    int height, width;
    int starty, startx;
};



extern void initTableWindow(Window *win);

extern void clearTableWindow(Window *win);

extern void destroyTableWindow(Window *win);

class ConsoleTable {
public:
    ConsoleTable();
    ~ConsoleTable();
    typedef std::vector<std::string> ROW;
    typedef std::vector<ROW> Rows;
    ConsoleTable(std::initializer_list<std::string> headers);
    int rowCount();
    bool addRow_ex(std::vector<std::string> &&row);
    bool removeRow(unsigned int index);
    void updateRow_ex(unsigned int row, std::vector<std::string> &&newrowdata);
    void updateHeader(unsigned int header, std::string text);
    ROW getHeaders() const;
    ROW getRows(unsigned int row) const;

    void drawTable();

    void drawTable_win(WINDOW *win);


    const Rows& get_data();
private:
    void calculateColumnWidths(std::vector<int>& columnWidths);
    void drawTable_ex(int startRow, int startCol, const std::vector<int>& columnWidths);

    void drawTable_ex_win(WINDOW *win,int startRow, int startCol, const std::vector<int>& columnWidths);
private:
    Rows tableData;
};

#endif


#endif //CONSOLETABLE_CONSOLETABLE_H
