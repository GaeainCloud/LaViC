%ÏßÐÔ»¯
G_r_y = tf([-0.3308   -2.6183   -0.6154   -0.0967],[1.0000    8.2764    6.6579    3.2353   -0.2639]); 
G_p_y = tf([ -0.0062   -0.7583   -0.3078    0.0004],[1.0000    8.2764    6.6579    3.2353   -0.2639]);

%ldb
G_r_l = tf([-0.358 -2.825 -0.6109], [1 8.227 6.72 3.047]);
G_p_l = tf([-0.6691 -0.4672],[1 8.227 6.72 3.047]);










G_y = G_r_y/G_p_y;
figure(1);
% pzmap(G_r_y);
bode(G_r_y,G_r_l);
set(gca,'Xlim',[1e-2 1e4]);grid on;
saveas(gcf,['ft_' stralt strVc 'bode_rp.png']);
title(' dr2r');
% %Closed_Loop = G_y/(1+G_y);
figure(2);
bode(G_p_y,G_p_l);
set(gca,'Xlim',[1e-2 1e4]);grid on;
saveas(gcf,['ft_' stralt strVc 'bode_rp.png']);
 title('dr2p');
% % step(Closed_Loop,100);
% 
% G_r_l = tf([-0.358 -2.825 -0.6109], [-1 8.227 6.72 3.047]);
% G_p_l = tf([-0.8877 -0.3385],[-1 8.227 6.72 3.047]);
% G_l = G_r_l/G_p_l;
% figure(3);
% margin(G_r_l);
% set(gca,'Xlim',[1e-2 1e4]);grid on;
% saveas(gcf,['ft_' stralt strVc 'bode_rp.png']);
% % title('ldb dr2r');
% figure(4);
% margin(G_p_l);
% set(gca,'Xlim',[1e-2 1e4]);grid on;
% saveas(gcf,['ft_' stralt strVc 'bode_rp.png']);
% % title('ldb dr2p');
% 
% 
% 
% 
% 
% 
% 
% 
% 




  