#include "ConsoleTable.h"

#define max_row_height (10)
#define max_colum_width (100)


#ifdef defined(Q_OS_LINUX)
void initTableWindow(Window *win)
{
    int screen_height, screen_width;
    getmaxyx(stdscr, screen_height, screen_width);

    win->height = screen_height;
    win->width = screen_width;
    win->starty = 0;
    win->startx = 0;

    win->win = newwin(win->height, win->width, win->starty, win->startx);
    box(win->win, 0, 0);
    wrefresh(win->win);
}

void clearTableWindow(Window *win) {
    werase(win->win);
    box(win->win, 0, 0);
    wrefresh(win->win);
}

void destroyTableWindow(Window *win) {
    delwin(win->win);
}

ConsoleTable::ConsoleTable()
{

}

ConsoleTable::~ConsoleTable()
{

}

ConsoleTable::ConsoleTable(std::initializer_list<std::string> headers)
{
    auto r = ROW{headers};
    tableData.push_back(std::move(r));
}


int ConsoleTable::rowCount()
{
    return tableData.size()-1;
}

bool ConsoleTable::addRow_ex(std::vector<std::string> &&row)
{
    if (row.size() > tableData[0].size()) {
        return false;
    }
    tableData.push_back(std::move(row));
    return true;
}


bool ConsoleTable::removeRow(unsigned int index) {
    if (index > tableData.size())
    {
        return false;
    }
    tableData.erase(tableData.begin() + 1 + index);
    return true;
}



ConsoleTable::ROW ConsoleTable::getHeaders() const {
    return tableData[0];
}


ConsoleTable::ROW  ConsoleTable::getRows(unsigned int row) const {
    return tableData[row+1];
}

void ConsoleTable::drawTable()
{
    // è®¡ç®åçå®½åº¦
    std::vector<int> columnWidths;
    calculateColumnWidths(columnWidths);

    // è®¾ç½®è¡¨æ ¼èµ·å§ä½ç½®
    int startRow = 1;
    int startCol = 1;
    // ç»å¶è¡¨æ ¼
    clear();
    drawTable_ex(startRow, startCol, columnWidths);
}

void ConsoleTable::drawTable_win(WINDOW *win)
{
    // è®¡ç®åçå®½åº¦
    std::vector<int> columnWidths;
    calculateColumnWidths(columnWidths);

    // è®¾ç½®è¡¨æ ¼èµ·å§ä½ç½®
    int startRow = 1;
    int startCol = 1;
    // ç»å¶è¡¨æ ¼
    // clear();
    drawTable_ex_win(win,startRow, startCol, columnWidths);
}

const ConsoleTable::Rows &ConsoleTable::get_data()
{
    return tableData;
}

void ConsoleTable::calculateColumnWidths(std::vector<int> &columnWidths)
{
        const std::vector<std::vector<std::string>>& data = tableData;
    int numRows = data.size();
    int numCols = data[0].size();

    // åå§ååå®½åº¦ä¸º0
    columnWidths.resize(numCols, 0);

    // éåæ°æ®ï¼æ¾å°æ¯åçæå¤§å®½åº¦
    for (int col = 0; col < numCols; ++col) {
        for (int row = 0; row < numRows; ++row) {
            std::string content = data[row][col];
            // æååå®¹ï¼è®¡ç®æ¯è¡çæå¤§å®½åº¦
            size_t pos = 0;
            while ((pos = content.find('\n')) != std::string::npos) {
                columnWidths[col] = std::max(columnWidths[col], static_cast<int>(pos));
                content.erase(0, pos + 1);
            }
            columnWidths[col] = std::max(columnWidths[col], static_cast<int>(content.size()));
        }
        // æ·»å ä¸äºé¢å¤çç©ºé´ï¼ç¡®ä¿åå®¹ä¸ä¼ç´§è´´è¾¹ç
        columnWidths[col] += 2; // å¯æ ¹æ®éè¦è°æ´
        columnWidths[col] = std::min(columnWidths[col], max_colum_width);
    }
}

// ç»å¶è¡¨æ ¼data
void ConsoleTable::drawTable_ex(int startRow, int startCol, const std::vector<int>& columnWidths)
{
    const std::vector<std::vector<std::string>>& data = tableData;
    int numRows = data.size();
    int numCols = data[0].size();

    // å®ä¹è¡¨æ ¼çº¿çå­ç¬¦
    const char corner = '+';
    const char horizontal = '-';
    const char vertical = '|';

    // ç»å¶è¡¨å¤´åè¡¨æ ¼æ°æ®
    for (int row = 0; row < numRows; ++row) {
        int currentRow = startRow + row * 3; // æ¯è¡é´éä¸¤ä¸ªè¡ä½ä¸ºè¡¨æ ¼çº¿
        int currentCol = startCol;

        for (int col = 0; col < numCols; ++col) {
            // ç»å¶ååæ ¼çå·¦è¾¹ç
            mvprintw(currentRow, currentCol, "%c", vertical);
            mvprintw(currentRow + 1, currentCol, "%c", vertical);
            mvprintw(currentRow + 2, currentCol, "%c", vertical);

            // ç»å¶ååæ ¼åå®¹ï¼æ¯ææ¢è¡æ¾ç¤º
            std::string content = data[row][col];
            int contentRow = 0;
            size_t pos = 0;
            while ((pos = content.find('\n')) != std::string::npos) {
                mvprintw(currentRow + contentRow, currentCol + 1, content.substr(0, pos).c_str());
                content.erase(0, pos + 1);
                ++contentRow;
            }
            mvprintw(currentRow + contentRow, currentCol + 1, content.c_str());

            // ç»å¶ååæ ¼çåºé¨è¾¹ç
            mvprintw(currentRow + contentRow + 1, currentCol, std::string(columnWidths[col], horizontal).c_str());

            currentCol += columnWidths[col] + 1; // å ä¸åå®½åä¸ä¸ªç©ºæ ¼
        }

        // ç»å¶æåä¸åçå³è¾¹ç
        mvprintw(currentRow, currentCol, "%c", vertical);
        mvprintw(currentRow + 1, currentCol, "%c", vertical);
        mvprintw(currentRow + 2, currentCol, "%c", vertical);
    }

    // ç»å¶åºé¨çè¡¨æ ¼çº¿
    int bottomRow = startRow + numRows * 3;
    int currentCol = startCol;
    for (int col = 0; col < numCols; ++col) {
        mvprintw(bottomRow, currentCol, "%c", corner);
        mvprintw(bottomRow, currentCol + columnWidths[col] + 1, "%c", col == numCols - 1 ? corner : '+');
        mvprintw(bottomRow + 1, currentCol, std::string(columnWidths[col] + 1, horizontal).c_str());
        currentCol += columnWidths[col] + 1; // å ä¸åå®½åä¸ä¸ªç©ºæ ¼
    }
    mvprintw(bottomRow, currentCol, "%c", corner);

    refresh(); // å·æ°å±å¹
}

void ConsoleTable::drawTable_ex_win(WINDOW *win, int startRow, int startCol, const std::vector<int> &columnWidths)
{

    const std::vector<std::vector<std::string>>& data = tableData;
    int numRows = data.size();
    int numCols = data[0].size();

    // å®ä¹è¡¨æ ¼çº¿çå­ç¬¦
    const char corner = '+';
    const char horizontal = '-';
    const char vertical = '|';

    // ç»å¶è¡¨å¤´åè¡¨æ ¼æ°æ®
    for (int row = 0; row < numRows; ++row) {
        int currentRow = startRow + row * 3; // æ¯è¡é´éä¸¤ä¸ªè¡ä½ä¸ºè¡¨æ ¼çº¿
        int currentCol = startCol;

        for (int col = 0; col < numCols; ++col) {
            // ç»å¶ååæ ¼çå·¦è¾¹ç
            mvwprintw(win,currentRow, currentCol, "%c", vertical);
            mvwprintw(win,currentRow + 1, currentCol, "%c", vertical);
            mvwprintw(win,currentRow + 2, currentCol, "%c", vertical);

            // ç»å¶ååæ ¼åå®¹ï¼æ¯ææ¢è¡æ¾ç¤º
            std::string content = data[row][col];
            int contentRow = 0;
            size_t pos = 0;
            while ((pos = content.find('\n')) != std::string::npos) {
                mvwprintw(win,currentRow + contentRow, currentCol + 1, content.substr(0, pos).c_str());
                content.erase(0, pos + 1);
                ++contentRow;
            }
            mvwprintw(win,currentRow + contentRow, currentCol + 1, content.c_str());

            // ç»å¶ååæ ¼çåºé¨è¾¹ç
            mvwprintw(win,currentRow + contentRow + 1, currentCol, std::string(columnWidths[col], horizontal).c_str());

            currentCol += columnWidths[col] + 1; // å ä¸åå®½åä¸ä¸ªç©ºæ ¼
        }

        // ç»å¶æåä¸åçå³è¾¹ç
        mvwprintw(win,currentRow, currentCol, "%c", vertical);
        mvwprintw(win,currentRow + 1, currentCol, "%c", vertical);
        mvwprintw(win,currentRow + 2, currentCol, "%c", vertical);
    }

    // ç»å¶åºé¨çè¡¨æ ¼çº¿
    int bottomRow = startRow + numRows * 3;
    int currentCol = startCol;
    for (int col = 0; col < numCols; ++col) {
        mvwprintw(win,bottomRow, currentCol, "%c", corner);
        mvwprintw(win,bottomRow, currentCol + columnWidths[col] + 1, "%c", col == numCols - 1 ? corner : '+');
        mvwprintw(win,bottomRow + 1, currentCol, std::string(columnWidths[col] + 1, horizontal).c_str());
        currentCol += columnWidths[col] + 1; // å ä¸åå®½åä¸ä¸ªç©ºæ ¼
    }
    mvwprintw(win,bottomRow, currentCol, "%c", corner);

}

void ConsoleTable::updateRow_ex(unsigned int row, std::vector<std::string> &&newrowdata)
{
    unsigned int data_row = (row+1);
    if (data_row > tableData.size() - 1)
    {
        return;
    }
    if (newrowdata.size() > tableData[0].size())
    {
        return;
    }

    tableData[data_row] = std::move(newrowdata);
}

void ConsoleTable::updateHeader(unsigned int header, std::string text) {
    if (header > tableData[0].size())
    {
        return;
    }

    tableData[0][header] = text;
}
#endif

