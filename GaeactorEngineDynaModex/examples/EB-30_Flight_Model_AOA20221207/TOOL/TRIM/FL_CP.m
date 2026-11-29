wnact = 25; xiact = 0.7;
aer = tf([wnact^2],[1 2*wnact*xiact wnact^2]);
jf = tf(1,[1 0]);
W1 = tf(1,[0.01 1]);
W3 = tf(1,[0.5 1]);
wn = 20; xi = 0.7;
W2 = 1;%tf(wn^2,[1 2*wn*xi wn^2]);
Wg = tf([1 0],[1 0.5]);
% Wg = 0;
% 基准速度10m/s
 Vcb = 10;
 
flag = 6;  %flag:[1,6]
switch flag
    case 1
       %% 俯仰通道 飞行段 flag = 1
        ix = [0 20000];
%         Vkp = [0.6 1.2];
%         Vki = [2.2 1.7];
%         kpt = 0.3;
          kp = 1;
          ki = 2;
          kpt = 0.4;


        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 1:7%[4]-
                strVc = ['Vc' num2str(V_trim(j)) '_'];
%                 kp = interp1(ix,Vkp,A_trim(i));
%                 ki = interp1(ix,Vki,A_trim(i));
%                 kp = kp*Vcb/V_trim(j);
%                 ki = ki*Vcb/V_trim(j);


                [A_trim(i) V_trim(j)]
                %角速率 de->q
                num = TL_ntc{i,1}(j*6-5,1:4);
                den = TL_ntc{i,1}(j*6,1:4);
                Geq = tf(num,den)*aer;
                tfq = Geq/(1-kp*W2*Geq)*(-ki)*jf;
                %杨红英改 2022/06/08
                %tfq = Geq*(-kp*W2-ki*jf);
                figure(1);
                margin(tfq);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['ft_' stralt strVc 'bode_eq.png']);

                figure(2);
                Closed_Loop = tfq/(1+tfq);
                step(Closed_Loop,20);
                grid on;
                saveas(gcf,['ft_' stralt strVc 'step_eq.png']);

                %俯仰角
                tft = Closed_Loop*jf*kpt*W1;
                figure(3);
                margin(tft);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['ft_' stralt strVc 'bode_et.png']);

                figure(4);
                Closed_Loop = tft/(1+tft);
                step(Closed_Loop,20);
                grid on;
                saveas(gcf,['ft_' stralt strVc 'step_et.png']);
            end
        end
    case 2
       %% 俯仰通道 起着段 flag = 2
        ix = [0 20000];
        Vkp = [0.6 1.2];
        Vki = [2.2 1.7];
        kpt = 0.7;
        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 1:8%[4]
                strVc = ['Vc' num2str(V_trim(j)) '_'];
                kp = interp1(ix,Vkp,A_trim(i));
                ki = interp1(ix,Vki,A_trim(i));
                kp = kp*Vcb/V_trim(j);
                ki = ki*Vcb/V_trim(j);
                % kp = 0.5;
                % ki = 3.0;
                [A_trim(i) V_trim(j)]
                %角速率
                num = TL_ntc{i,1}(j*6-5,1:4);
                den = TL_ntc{i,1}(j*6,1:4);
                Geq = tf(num,den)*aer;
                tfq = Geq*(-kp*W2-ki*jf);
                figure(5);
                margin(tfq);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['tl_' stralt strVc 'bode_eq.png']);

                figure(6);
                Closed_Loop = tfq/(1+tfq);
                step(Closed_Loop,4);
                grid on;
                saveas(gcf,['tl_' stralt strVc 'step_eq.png']);

                %俯仰角
                tft = Closed_Loop*jf*kpt*W1;
                figure(7);
                margin(tft);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['tl_' stralt strVc 'bode_et.png']);

                figure(8);
                Closed_Loop = tft/(1+tft);
                step(Closed_Loop,8);
                grid on;
                saveas(gcf,['tl_' stralt strVc 'step_et.png']);
            end
        end
    case 3
        %% 偏航通道 起着段   flag = 3
        ix = [0 20000];
        % Vkp = [3 3];
        % Vki = [0.8 0.8];
%         Vkp = [4 4];
%         Vki = [2.2 2.2];
        Vkp = [3 3];
        Vki = [8 8];
        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 1:7 %1:8
                strVc = ['Vc' num2str(V_trim(j)) '_'];
                kp = interp1(ix,Vkp,A_trim(i));
                ki = interp1(ix,Vki,A_trim(i));
                kp = kp*12/V_trim(j);
                ki = ki*12/V_trim(j);
                % kp = 3.0;
                % ki = 2.0;
                [A_trim(i) V_trim(j)]
                %角速率 dr->r
                num = TL_ntc{i,1}(j*6-1,5:8);
                den = TL_ntc{i,1}(j*6,5:8);
                Grr = tf(num,den)*aer;

                %Closed_Loop = (kp*W2*Grr+ki*jf*Grr)/(kp*W2*Wg*Grr+ki*jf*Grr - 1);  %计算怎么来的
                %tfr = Closed_Loop/(1-Closed_Loop);
                %tfr = -kp*W2*Grr-ki*jf*Grr;

                %杨红英2022/06/21
                tfr = Grr/(1-Grr*Wg*W2*kp)*(-ki*jf);
                Closed_Loop = tfr/(1+tfr);
                figure(9);
                margin(tfr);
                set(gca,'Xlim',[1e-2 1e4]);grid on;
                saveas(gcf,['tl_' stralt strVc 'bode_rr.png']);

                figure(10);
                step(Closed_Loop,20);
                grid on;
                saveas(gcf,['tl_' stralt strVc 'step_rr.png']);
            end
        end
    case 4
        %偏航通道飞行段    flag = 4
        ix = [0 20000];
        krs = 3;
        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 1:4
                strVc = ['Vc' num2str(V_trim(j)) '_'];

                % %角速率 da->phi
                num = TL_ntc{i,1}(j*6-4,1:4);
                den = TL_ntc{i,1}(j*6-3,1:4);
                Gaphi = tf(num,den)*aer;

                tfphi = Gaphi*krs;
                figure(19);
                margin(tfphi);
                set(gca,'Xlim',[1e-2 1e4]);grid on;
                saveas(gcf,['ft_' stralt strVc 'bode_phi.png']);

                Closed_Loop = tfphi/1+tfphi;
                figure(20);
                step(Closed_Loop,5);
                grid on;
                saveas(gcf,['ft_' stralt strVc 'step_phi.png']);

            end
        end

%%

    case 5

        %% 滚转通道 起着段   flag = 5
        ix = [0 20000];
        % Vkp = [5 5];
        % Vki = [25 25];
        % kpf = 0.5;
        kp = 5;
        ki = 5.0;
        kpf = 0.45;

        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 1
                strVc = ['Vc' num2str(V_trim(j)) '_'];
                % kp = interp1(ix,Vkp,A_trim(i));
                % ki = interp1(ix,Vki,A_trim(i));
                % kp = kp*12/V_trim(j);
                % ki = ki*12/V_trim(j);

                [A_trim(i) V_trim(j)]
                %角速率  da->p
                num = TL_ntc{i,1}(j*6-3,5:8);
                den = TL_ntc{i,1}(j*6-2,5:8);
                Gap = tf(num,den);%*aer;
                %p->dot.phi
%                 Gap = Gap * tf([1,0],[1, -9.8/9]);
                %tfp = Gap*(-kp*W3-ki*jf);
                tfp = Gap/(1-kp*W3*Gap)*(-ki)*jf;
                figure(11);
                margin(tfp);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['tl_' stralt strVc 'bode_ap.png']);

                figure(12);
                Closed_Loop = tfp/(1+tfp);
                step(Closed_Loop,20);  
                grid on;
                saveas(gcf,['tl_' stralt strVc 'step_ap.png']);

                %滚转角
                tff = Closed_Loop*jf*kpf*W1;
                figure(13);
                margin(tff);
                set(gca,'Xlim',[1e-1 1e4]);grid on;
                saveas(gcf,['tl_' stralt strVc 'bode_af.png']);

                figure(14);
                Closed_Loop = tff/(1+tff);
                step(Closed_Loop,20);
                grid on;
                saveas(gcf,['tl_' stralt strVc 'step_af.png']);
            end
        end

    case 6

    %% 滚转偏航通道 飞行段    flag = 6
        ix = [0 20000];
        iv = [9 15];
%         Vkp = [9 9];
%         Vki = [15 3];
%         % Akpf = [0.2 0.1];
%         % Vkr = [5 3];      
%         kr = 3;
%         kphi = 0.2;
    
         kp = 1;
         ki = 8;
         kr = 2;
         kphi = 0.2;
         

        for i = [1]
            stralt = ['Alt' num2str(A_trim(i)/1000) '_'];
            for j = 4
                strVc = ['Vc' num2str(V_trim(j)) '_'];
%按照高度插值
%                 kp = interp1(ix,Vkp,A_trim(i));
%                 ki = interp1(ix,Vki,A_trim(i));
%                 kphi = interp1(ix,Akpf,A_trim(i));
%                 kr = interp1(ix,Vkr,A_trim(i));
%                 kp = kp*((Vcb+2)/V_trim(j))^1;
%                 ki = ki*((Vcb+2)/V_trim(j))^1;

%按照速度点插值
                kp = kp*((Vcb+2)/V_trim(j))^0.5;
                ki = ki*((Vcb+2)/V_trim(j))^0.5;
%                 kr = kr*((Vcb+2)/V_trim(j))^1;
                
                [A_trim(i) V_trim(j)]
                % % %角速率
                % num = TL_ntc{i,1}(j*6-5,5:9);
                % den = TL_ntc{i,1}(j*6-4,5:9);
                % Grp = tf(num,den);%*aer;

                % 杨红英增加增稳项2022/06/20
                % dr->r
                num = TL_ntc{i,1}(j*6-1,5:9);
                den = TL_ntc{i,1}(j*6,5:9);
                Gr1 = tf(num,den);
                % dr->p
                num1 = TL_ntc{i,1}(j*6-5,5:9);
                den1 = TL_ntc{i,1}(j*6-4,5:9);
                Gr1 = Gr1/(1-Gr1*kr*Wg);
                Gr = tf(num1,den1);
                %p->r
                Gr2 = tf(num1,den1)/tf(num,den);
                Grp = Gr1*Gr2;%*aer;


                %杨红英 2022/06/10
                % tfp = Grp*(-kp*W3-ki*jf);
                tfp = Grp/(1-kp*W3*Grp)*(-ki)*jf;

                figure(15);
                margin(tfp);
                set(gca,'Xlim',[1e-2 1e4]);grid on;
                saveas(gcf,['ft_' stralt strVc 'bode_rp.png']);

                figure(16);
                Closed_Loop = tfp/(1+tfp);
                step(Closed_Loop,30);
                grid on;
                saveas(gcf,['ft_' stralt strVc 'step_rp.png']);

                %滚转角
                tff = Closed_Loop*jf*kphi*W1;
                figure(17);
                margin(tff);
                set(gca,'Xlim',[1e-2 1e4]);grid on;
                saveas(gcf,['ft_' stralt strVc 'bode_rf.png']);

                figure(18);
                Closed_Loop = tff/(1+tff);
                step(Closed_Loop,30);
                grid on;
                saveas(gcf,['ft_' stralt strVc 'step_rf.png']);
            end
        end
end