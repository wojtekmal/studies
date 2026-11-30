package nerwowiec;

import java.time.Duration;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;
import java.util.List;
import java.util.Random;

public final class ParallelMain {
    private static final Random rng = new Random();

    private static List<Integer> getRandomStack(int x) {
        List<Integer> result = new ArrayList<>();
        for (int i = 0; i < x; i++) {
            result.add(rng.nextInt(GameRules.MIN_CARD, GameRules.MAX_CARD + 1));
        }
        return result;
    }

    private static void test1() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer(), new SimplePlayer(), new SimplePlayer(),
                new SimplePlayer(), new SimplePlayer(), new SimplePlayer());

        Iterator<Integer> stack1 = getRandomStack(10).iterator();
        Iterator<Integer> stack2 = getRandomStack(10).iterator();
        Iterator<Integer> stack3 = getRandomStack(10).iterator();
        Iterator<Integer> stack4 = getRandomStack(10).iterator();
        Iterator<Integer> stack5 = getRandomStack(10).iterator();
        Iterator<Integer> stack6 = getRandomStack(10).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2, stack3, stack4, stack5, stack6);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(10));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test2() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SimplePlayer(), new SimplePlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack2 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(1));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test3() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer(), new SimplePlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack2 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofMillis(299));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test4() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer(), new SimplePlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack2 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofMillis(301));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test5() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofMillis(301));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test6() throws InterruptedException {
        int n = 1000;
        int m = 10;

        Engine engine = new ParallelEngine();
        List<Player> players = new ArrayList<>();
        List<Iterator<Integer>> stacks = new ArrayList<>();

        for (int i = 0; i < n; i++) {
            players.add(new SimplePlayer());
            stacks.add(getRandomStack(m).iterator());
        }

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(10));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test65() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer(), new SleepingPlayer(), new SleepingPlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack2 = Arrays.asList(12, 4, 6, 11, 2).iterator();
        Iterator<Integer> stack3 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2, stack3);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(1));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }
    }

    private static void test7() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = new ArrayList<>();
        List<Iterator<Integer>> stacks = new ArrayList<>();

        players.add(new SleepingPlayer());
        players.add(new SleepingPlayer());
        stacks.add(Arrays.asList(2, 1, 3, 7, 4).iterator());
        stacks.add(Arrays.asList(2, 1, 3, 7, 2).iterator());

        Thread gameThread = new Thread(() -> {
            try {
                List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(1000));
                for (RecordedMove recordedMove : transcript) {
                    System.err.println(recordedMove);
                }
            } catch (InterruptedException e) {
                System.err.println("Interrupted!");
            }
        });

        System.out.println("Start");
        gameThread.start();
        System.out.println("Before Interrupt");
        gameThread.interrupt();
        gameThread.join();
        System.out.println("After Interrupt");
    }

    private static void test8() throws InterruptedException {
        Engine engine = new ParallelEngine();
        List<Player> players = Arrays.asList(new SlowPlayer(), new SimplePlayer());

        Iterator<Integer> stack1 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack2 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks = Arrays.asList(stack1, stack2);

        List<RecordedMove> transcript = engine.playGame(players, stacks, Duration.ofSeconds(1));
        for (RecordedMove recordedMove : transcript) {
            System.err.println(recordedMove);
        }

        Iterator<Integer> stack3 = Arrays.asList(10, 3, 5, 13, 1).iterator();
        Iterator<Integer> stack4 = Arrays.asList(12, 4, 6, 11, 2).iterator();

        List<Iterator<Integer>> stacks2 = Arrays.asList(stack3, stack4);
        List<RecordedMove> transcript2 = engine.playGame(players, stacks2, Duration.ofSeconds(1));
        for (RecordedMove recordedMove : transcript2) {
            System.err.println(recordedMove);
        }
    }

    public static void main(String[] args) throws InterruptedException {
        // System.err.println("Test 1");
        // test1();
        /*System.err.println("Test 2");
        test2();
        System.out.println("Number of threads " + Thread.activeCount());

        System.err.println("Test 3");
        test3();
        System.out.println("Number of threads " + Thread.activeCount());

        System.err.println("Test 4");
        test4();
        System.out.println("Number of threads " + Thread.activeCount());

        System.err.println("Test 5");
        test5();
        System.out.println("Number of threads " + Thread.activeCount());

        System.err.println("Test 6");
        test6();
        System.out.println("Number of threads " + Thread.activeCount());

        System.err.println("Test 65");
        test65();
        System.out.println("Number of threads " + Thread.activeCount());*/

        System.err.println("Test 7");
        test7();
        System.out.println("Number of threads " + Thread.activeCount());

        //System.err.println("Test 8");
        //test8();
    }
}