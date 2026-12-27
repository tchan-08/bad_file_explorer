#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <ncurses.h>
#include <dirent.h>
#include <sys/stat.h>

#define WIDTH 50
#define HEIGHT 20

#define RECORD_LIST_START_ROW 4
#define RECORDS_PER_PAGE 12

#define ENTER_KEY 10

typedef struct dirent dirent;
typedef struct stat fileStat;

typedef struct record {
  char name[256];
  size_t fileSize;
} record;

void fillRecord(record *rec, fileStat *fs, char name[]) {
  snprintf(rec->name, sizeof(rec->name), "%s", name);
  rec->fileSize = fs->st_size / 1000;
}

int searchDir(char *path, record *list) {
  int found = 0;
  DIR *curr = opendir(path);
  if (curr == NULL)
    return -1;
  dirent *file;
  fileStat fs;
  char filePath[1024];
  while ((file = readdir(curr)) != NULL) {
    snprintf(filePath, sizeof(filePath), "%s/%s", path, file->d_name);
    int ret = stat(filePath, &fs);
    if (ret == 0) {
      record rec;
      fillRecord(&rec, &fs, file->d_name);
      list[found] = rec;
      found++;
    }
  }
  closedir(curr);
  return found;
}

int clamp(int lb, int x, int ub) {
  if (x < lb) {
    x = lb;
  } else if (x > ub) {
    x = ub;
  }
  return x;
}

void displayMenu(WINDOW *win, record *list, int n, int highlighted, char *path,
                 int currFirstRec, int page) {
  box(win, '#', '=');
  int width, height;
  int recordY = 5;
  getmaxyx(win, width, height);
  if (n > 0) {
    wattron(win, A_REVERSE);
    mvwprintw(win, 1, width / 4, "F1 to search");
    wattroff(win, A_REVERSE);
    mvwprintw(win, 3, (width / 4) * 3, "Current directory: %s", path);
    mvwprintw(win, 3, width / 4, "Page %d", page + 1);
    mvwprintw(win, RECORD_LIST_START_ROW, width / 2, "%d files detected",
              clamp(0, n, n));
    for (int i = currFirstRec; i < n && i < currFirstRec + RECORDS_PER_PAGE; i++) {
      if (i == highlighted - 1) {
        wattron(win, A_REVERSE);
        mvwprintw(win, recordY, width / 2, "Name: %-10.10s | Size: %6zuKB",
                  list[i].name, list[i].fileSize);
        wattroff(win, A_REVERSE);
      } else {
           mvwprintw(win, recordY, width / 2, "Name: %-10.10s | Size: %6zuKB",
              list[i].name, list[i].fileSize);
      }
      recordY++;
    }
  } else {
    mvwprintw(win, 2, width / 2, "Searching: %s", path);
  }
  wrefresh(win);
}

void menu(WINDOW *win, record *list, char *path) {
  int highlighted = 0;
  int n = searchDir(path, list);
  int currFirstRec = 0;
  int page = 0;
  displayMenu(win, list, n, highlighted, path, currFirstRec, page);
  int curr = 0;
  bool selecting = true;
  while (selecting) {
    curr = wgetch(win);
    switch (curr) {
    case KEY_F(1):
      mvwprintw(win, 2, 2, "Searching: %-34s", "");
      echo();
      curs_set(1);
      mvwgetnstr(win, 2, 13, path, 127);
      n = searchDir(path, list);
      currFirstRec = 0;
      highlighted = 1;
      noecho();
      curs_set(0);
      break;
    case KEY_UP:
      if (highlighted > 1) {
        if (highlighted <= currFirstRec + 1) {
          currFirstRec -= RECORDS_PER_PAGE;
          page--;
        }
        highlighted--;
      }
      break;
    case KEY_DOWN:
      if (highlighted < n) {
        if (highlighted >= currFirstRec + RECORDS_PER_PAGE) {
          currFirstRec += RECORDS_PER_PAGE;
          page++;
        }
        highlighted++;
      }
      break;
    case ENTER_KEY:
      selecting = false;
      break;
    }
    wclear(win);
    displayMenu(win, list, n, highlighted, path, currFirstRec, page);
  }
}

void destroyWin(WINDOW *win) {
  wclear(win);
  wrefresh(win);
  delwin(win);
  win = NULL;
}

int main(int argc, char *argv[]) {
  initscr();
  cbreak();
  noecho();
  WINDOW *win;
  win = newwin(HEIGHT, WIDTH, 0, 0);
  keypad(win, TRUE);
  curs_set(0);
  char *path = malloc(sizeof(char) * 128);
  memset(path, 0, 128);
  record *list = malloc(sizeof(record) * 128);
  menu(win, list, path);
  free(list);
  free(path);
  destroyWin(win);
  endwin();
  clear();
}

