/* Ten laps of 3000 meters: how many kilometers? */
int main(void) {
    int meters = 0;
    for (int lap = 0; lap < 10; lap = lap + 1)
        meters = meters + 3000;
    return meters / 1000;
}
