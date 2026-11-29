import org.eclipse.jgit.api.Git;
import org.eclipse.jgit.api.errors.GitAPIException;
import org.eclipse.jgit.lib.ObjectId;
import org.eclipse.jgit.lib.Repository;
import org.eclipse.jgit.lib.RepositoryCache;
import org.eclipse.jgit.storage.file.FileRepositoryBuilder;
import org.eclipse.jgit.transport.URIish;
import org.eclipse.jgit.transport.UsernamePasswordCredentialsProvider;
import org.eclipse.jgit.util.FS;

import java.io.File;
import java.util.Date;

/**
 * 可用的gitLab
 * 克隆
 * pull
 * push
 */
public class GitLabPushExample {
    /**
     * Push file to git lab.
     *
     * @param repoPath  the repo path
     * @param username  the username
     * @param password  the password
     * @param remoteUrl the remote url
     */
    public static void pushFileToGitLab(String repoPath, String username, String password, String remoteUrl) {
        File repoDir = new File(repoPath);
        try {
            // 初始化本地仓库
            Repository repo = null;
            if (RepositoryCache.FileKey.isGitRepository(repoDir, FS.DETECTED)) {
                repo = new FileRepositoryBuilder()
                        .setGitDir(repoDir)
                        .build();
            }

            //判断仓库是否存在,不存在就初始化,存在就打开
            Git git = null;
            if(repo == null){
                 git = Git.init().setGitDir(repoDir).call();
            }else{
                 git = Git.open(repoDir);
            }

            //切换到main分支上
            String currentBranch = repo.getBranch();
            System.out.println("Current branch: " + currentBranch);

            if(!currentBranch.equals("main")) {
                git.checkout()
                        .setName("main")
                        .call();
            }

            // 添加修改后的文件到仓库
            git.add().addFilepattern(".").call();

            //提交更改
            git.commit().setMessage("commit agent" + new Date()).call();

            // 获取最新提交的哈希值
            ObjectId lastCommitId = repo.resolve("HEAD");
            String lastCommitHash = lastCommitId.getName();
            System.out.println(lastCommitHash);

            // 添加远程仓库
            git.remoteAdd().setName("main").setUri(new URIish(remoteUrl)).call();

            // 推送到远程仓库
            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            git.push()
                    .setRemote("main")
                    .setCredentialsProvider(credentialsProvider)
                    .call();
            
        } catch (Exception e) {
            e.printStackTrace();
        }
    }


    private static void pullFile(String localRepoPath, String username, String password, String remoteUrl) {

        File repoDir = new File(localRepoPath);
        try {

            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            // 拉取远程仓库到本地
            Git git = Git.open(new File(localRepoPath));
            git.pull()
                    .setRemote("origin")
                    .setRemoteBranchName("main")
                    .setCredentialsProvider(credentialsProvider)
                    .call();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    private static void cloneFile(String localRepoPath,String remoteRepoUrl,String username, String password) {
        try {
            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            // 克隆远程仓库到本地
            Git.cloneRepository()
                    .setURI(remoteRepoUrl)
                    .setDirectory(new File(localRepoPath))
                    .call();

            System.out.println("Repository cloned successfully to " + localRepoPath);

        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        // 本地Git仓库路径
        String localPath = "D:\\pullAgent";
        // 远程GitLab仓库的URL
        String remoteUrl = System.getenv("GITLAB_EXAMPLE_REMOTE_URL");
        // GitLab用户名和密码
        String username = System.getenv("GITLAB_EXAMPLE_USERNAME");
        String password = System.getenv("GITLAB_EXAMPLE_PASSWORD");
        if (remoteUrl == null || remoteUrl.trim().isEmpty()
                || username == null || username.trim().isEmpty()
                || password == null || password.isEmpty()) {
            throw new IllegalStateException(
                    "Set GITLAB_EXAMPLE_REMOTE_URL, GITLAB_EXAMPLE_USERNAME and GITLAB_EXAMPLE_PASSWORD.");
        }

        // 要推送的文件路径
        String filePath = "D:\\java\\01.software\\06.idea\\workspace\\lavic-service\\lavic_user\\src\\main\\resources\\user.json";

        cloneFile(localPath, remoteUrl, username, password);


        pullFile(localPath, username, password, remoteUrl);

        // 将文件推送到GitLab
        pushFileToGitLab(localPath, username, password, remoteUrl);
    }
}