class ChatApp {
    constructor() {
        this.serverUrl = 'http://101.43.254.100:8088';
        this.currentSessionId = null;
        this.sessions = [];
        this.models = [];
        this.selectedModel = null;
        
        // 等待DOM完全加载后再初始化
        if (document.readyState === 'loading') {
            document.addEventListener('DOMContentLoaded', () => this.initializeApp());
        } else {
            this.initializeApp();
        }
    }

    initializeApp() {
        console.log('Initializing ChatApp...');
        this.bindEvents();
        this.loadSessions();
        this.loadModels();
    }

    bindEvents() {
        console.log('Binding events...');
        
        // 新建对话按钮
        const newChatBtn = document.getElementById('newChatBtn');
        const welcomeNewChatBtn = document.getElementById('welcomeNewChatBtn');
        const chatNewChatBtn = document.getElementById('chatNewChatBtn');
        const sendBtn = document.getElementById('sendBtn');
        const messageInput = document.getElementById('messageInput');
        const menuBtn = document.getElementById('menuBtn');
        
        console.log('Found elements:', { newChatBtn, welcomeNewChatBtn, chatNewChatBtn, sendBtn, messageInput, menuBtn });
        
        if (newChatBtn) {
            newChatBtn.addEventListener('click', () => this.showModelModal());
        }
        if (welcomeNewChatBtn) {
            welcomeNewChatBtn.addEventListener('click', () => this.showModelModal());
        }
        if (chatNewChatBtn) {
            chatNewChatBtn.addEventListener('click', () => this.showModelModal());
        }
        
        // 菜单按钮（移动端）
        if (menuBtn) {
            menuBtn.addEventListener('click', () => this.toggleSidebar());
        }
        
        // 遮罩层点击关闭侧边栏
        const sidebarOverlay = document.getElementById('sidebarOverlay');
        if (sidebarOverlay) {
            sidebarOverlay.addEventListener('click', () => this.closeSidebar());
        }
        
        // 发送消息
        if (sendBtn) {
            sendBtn.addEventListener('click', () => {
                console.log('Send button clicked');
                this.sendMessage();
            });
        }
        
        if (messageInput) {
            messageInput.addEventListener('keydown', (e) => {
                console.log('Key pressed:', e.key);
                // 只在非移动端（屏幕宽度 > 768px）时，Enter 键发送消息
                if (e.key === 'Enter' && !e.shiftKey && window.innerWidth > 768) {
                    e.preventDefault();
                    console.log('Enter key pressed (without Shift)');
                    this.sendMessage();
                }
            });
        }

        // 字符计数和自适应高度
        document.getElementById('messageInput').addEventListener('input', (e) => {
            this.updateCharCount(e.target.value.length);
            this.autoResizeTextarea(e.target);
        });

        // 模态框控制
        document.getElementById('closeModal').addEventListener('click', () => this.hideModelModal());
        document.getElementById('cancelBtn').addEventListener('click', () => this.hideModelModal());
        document.getElementById('confirmBtn').addEventListener('click', () => this.createNewSession());

        // 点击模态框外部关闭
        document.getElementById('modelModal').addEventListener('click', (e) => {
            if (e.target.id === 'modelModal') {
                this.hideModelModal();
            }
        });
    }

    // API 调用方法
    async apiCall(endpoint, options = {}) {
        try {
            const response = await fetch(`${this.serverUrl}${endpoint}`, {
                headers: {
                    'Content-Type': 'application/json',
                    ...options.headers
                },
                ...options
            });

            if (!response.ok) {
                const errorText = await response.text();
                console.error('HTTP Error Response:', errorText);
                throw new Error(`HTTP error! status: ${response.status}, body: ${errorText}`);
            }

            return await response.json();
        } catch (error) {
            console.error('API调用失败:', error);
            this.showError('网络请求失败，请检查服务器连接');
            throw error;
        }
    }

    // 获取会话列表
    async loadSessions() {
        try {
            const data = await this.apiCall('/api/sessions');
            if (data.success) {
                this.sessions = data.data || [];
                this.renderSessionList();
            }
        } catch (error) {
            console.error('获取会话列表失败:', error);
        }
    }

    // 获取模型列表
    async loadModels() {
        try {
            const data = await this.apiCall('/api/models');
            if (data.success) {
                this.models = data.data || [];
            }
        } catch (error) {
            console.error('获取模型列表失败:', error);
        }
    }

    // 创建新会话
    async createNewSession() {
        if (!this.selectedModel) {
            this.showError('请选择一个模型');
            return;
        }

        try {
            const data = await this.apiCall('/api/session', {
                method: 'POST',
                body: JSON.stringify({ model: this.selectedModel })
            });

            if (data.success) {
                this.currentSessionId = data.data.session_id;
                this.hideModelModal();
                this.showChatInterface();
                await this.loadSessions(); // 刷新会话列表
                
                this.showToast('会话创建成功');
                
                // 移动端创建会话后关闭侧边栏
                if (window.innerWidth <= 768) {
                    this.closeSidebar();
                }
            }
        } catch (error) {
            console.error('创建会话失败:', error);
        }
    }

    // 发送消息
    async sendMessage() {
        console.log('sendMessage function called');
        const messageInput = document.getElementById('messageInput');
        const message = messageInput.value.trim();

        console.log('Message input value:', message);
        console.log('Current session ID:', this.currentSessionId);

        if (!message) {
            console.log('Message is empty');
            this.showError('请输入消息内容');
            return;
        }

        if (!this.currentSessionId) {
            console.log('No session selected');
            this.showError('请先创建或选择一个会话');
            return;
        }

        // 添加用户消息到界面
        this.addMessage('user', message);
        messageInput.value = '';
        this.updateCharCount(0);

        // 禁用输入和发送按钮
        this.setInputDisabled(true);

        try {
            // 发送消息到服务器
            const response = await fetch(`${this.serverUrl}/api/message/async`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json'
                },
                body: JSON.stringify({
                    session_id: this.currentSessionId,
                    message: message
                })
            });

            console.log('Response status:', response.status);
            console.log('Response ok:', response.ok);

            if (!response.ok) {
                throw new Error(`HTTP error! status: ${response.status}`);
            }

            // 处理流式响应
            if (!response.body) {
                throw new Error('Response body is empty');
            }

            const reader = response.body.getReader();
            const decoder = new TextDecoder();
            let assistantMessage = '';
            let messageElement = null;
            let hasReceivedResponse = false;
            let streamCompleted = false;
            let noDataTimeout = null;

            try {
                // 设置超时检测，如果 10 秒内没有收到任何数据，提示 Ollama 可能未启动
                noDataTimeout = setTimeout(() => {
                    if (!hasReceivedResponse && !streamCompleted) {
                        console.warn('10秒内未收到响应数据，Ollama 可能未启动');
                    }
                }, 10000);

                while (true) {
                    const { done, value } = await reader.read();
                    if (done) break;

                    const chunk = decoder.decode(value);
                    const lines = chunk.split('\n');

                    let doneReceived = false;
                    for (const line of lines) {
                        if (line.startsWith('data: ')) {
                            const content = line.substring(6);
                            
                            // 检查是否是错误信息
                            if (content.startsWith('ERROR:')) {
                                const errorMsg = content.substring(6);
                                throw new Error(errorMsg);
                            }
                            
                            if (content === '[DONE]') {
                                doneReceived = true;
                                streamCompleted = true;
                                break;
                            }

                            if (!messageElement) {
                                messageElement = this.addMessage('assistant', '');
                            }

                            // 解码 JSON 字符串，处理 Unicode 转义
                            const decodedContent = this.decodeJsonString(content);
                            
                            // 只有在收到非空内容时才标记为已收到响应
                            if (decodedContent && decodedContent.trim() !== '') {
                                assistantMessage += decodedContent;
                                hasReceivedResponse = true;
                                this.updateMessageContent(messageElement, assistantMessage);
                            }
                        }
                    }
                    
                    if (doneReceived) break;
                }
            } catch (readerError) {
                console.error('读取流数据失败:', readerError);
                if (!hasReceivedResponse && !streamCompleted) {
                    throw readerError;
                }
            } finally {
                if (noDataTimeout) {
                    clearTimeout(noDataTimeout);
                }
                try {
                    await reader.cancel();
                } catch (cancelError) {
                    console.warn('取消读取器时出错（可忽略）:', cancelError);
                }
            }

            // 如果没有收到任何响应数据，提示 Ollama 可能未启动
            if (!hasReceivedResponse && !streamCompleted && assistantMessage === '') {
                throw new Error('Ollama 服务未启动或无响应');
            }

        } catch (error) {
            console.error('发送消息失败:', error);
            this.showError(this.getOllamaErrorMessage(error));
        } finally {
            this.setInputDisabled(false);
        }
    }

    // 获取 Ollama 错误提示信息
    getOllamaErrorMessage(error) {
        const errorString = error.toString() || '';
        const errorMessage = error.message || '';
        
        // 检查是否是后端传递的错误信息（包含 OllamaLLMProvider::SendMessageStream failed）
        if (errorString.includes('OllamaLLMProvider::SendMessageStream failed')) {
            // 检查是否是模型加载失败（内存不足等）
            if (errorString.includes('status:500') || errorString.includes('status:503')) {
                return 'Ollama 模型加载失败，可能是系统内存不足。\n\n建议：\n1. 关闭其他占用内存的程序\n2. 选择更小的模型\n3. 增加系统内存';
            }
            // 检查是否是网络连接问题
            if (errorString.includes('send request failed') || errorString.includes('Connection')) {
                return 'Ollama 服务未启动或网络连接失败。\n\n请检查：\n1. Ollama 服务是否已启动\n2. 网络连接是否正常\n\n启动方法：\n在终端执行: ollama serve';
            }
            // 其他 Ollama 错误
            return 'Ollama 服务出现错误，请检查 Ollama 服务状态。\n\n启动方法：\n在终端执行: ollama serve';
        }
        
        // 检查是否是 Ollama 未启动或无响应
        if (errorString.includes('Ollama 服务未启动') || 
            errorString.includes('Ollama 服务未启动或无响应')) {
            return 'Ollama 服务未启动，请先启动 Ollama 服务后再试。\n\n启动方法：\n在终端执行: ollama serve';
        }
        
        // 检查是否是 Ollama 模型加载失败（内存不足等）
        if (errorString.includes('model requires more system memory') ||
            errorString.includes('model request too large') ||
            errorString.includes('Load failed') ||
            errorString.includes('system memory')) {
            return 'Ollama 模型加载失败，可能是系统内存不足。\n\n建议：\n1. 关闭其他占用内存的程序\n2. 选择更小的模型\n3. 增加系统内存';
        }
        
        // 检查是否是 Ollama 相关错误（网络连接问题）
        if (errorString.includes('Ollama') || 
            errorString.includes('Connection refused') ||
            errorString.includes('ECONNREFUSED') ||
            errorString.includes('send request failed') ||
            errorMessage.includes('network error') ||
            errorMessage.includes('ERR_INCOMPLETE_CHUNKED_ENCODING') ||
            errorMessage.includes('chunked encoding')) {
            return 'Ollama 服务未启动或网络连接失败。\n\n请检查：\n1. Ollama 服务是否已启动\n2. 网络连接是否正常\n\n启动方法：\n在终端执行: ollama serve';
        }
        
        // 检查是否是网络错误
        if (errorString.includes('Failed to fetch') || 
            errorString.includes('NetworkError') ||
            errorString.includes('fetch failed')) {
            return '网络连接失败，请检查网络连接或服务器是否运行';
        }
        
        // 默认错误信息
        return '消息发送失败，请稍后重试';
    }

    // 删除会话
    async deleteSession(sessionId, event) {
        event.stopPropagation();
        
        if (!confirm('确定要删除这个会话吗？')) {
            return;
        }

        try {
            const data = await this.apiCall(`/api/session/${sessionId}`, {
                method: 'DELETE'
            });

            if (data.success) {
                if (this.currentSessionId === sessionId) {
                    this.currentSessionId = null;
                    this.showWelcomeScreen();
                }
                await this.loadSessions();
                this.showToast('会话删除成功');
            }
        } catch (error) {
            console.error('删除会话失败:', error);
        }
    }

    // 获取会话历史
    async loadSessionHistory(sessionId) {
        try {
            const data = await this.apiCall(`/api/session/${sessionId}/history`);
            if (data.success) {
                this.renderMessages(data.data || []);
            }
        } catch (error) {
            console.error('获取会话历史失败:', error);
        }
    }

    // 界面渲染方法
    renderSessionList() {
        const sessionList = document.getElementById('sessionList');
        sessionList.innerHTML = '';

        this.sessions.forEach(session => {
            const sessionElement = document.createElement('div');
            sessionElement.className = `session-item ${this.currentSessionId === session.id ? 'active' : ''}`;
            sessionElement.innerHTML = `
                <div class="session-header">
                    <div class="session-time">${this.formatTime(session.updated_at)}</div>
                    <button class="session-delete" onclick="chatApp.deleteSession('${session.id}', event)">
                        <i class="fas fa-ellipsis-h"></i>
                    </button>
                </div>
                <div class="session-preview">${this.escapeHtml(session.first_user_message || '新对话')}</div>
                <div class="session-model">${this.escapeHtml(session.model)}</div>
            `;

            sessionElement.addEventListener('click', () => {
                this.currentSessionId = session.id;
                this.showChatInterface();
                this.clearChatMessages(); // 清空当前聊天框
                this.loadSessionHistory(session.id);
                this.renderSessionList(); // 更新激活状态
                
                // 移动端点击会话后关闭侧边栏
                if (window.innerWidth <= 768) {
                    this.closeSidebar();
                }
            });

            sessionList.appendChild(sessionElement);
        });
    }

    renderModelGrid() {
        const modelGrid = document.getElementById('modelGrid');
        modelGrid.innerHTML = '';

        this.models.forEach(model => {
            const modelElement = document.createElement('div');
            modelElement.className = 'model-item';
            modelElement.innerHTML = `
                <input type="radio" name="model" value="${model.name}" class="model-radio" id="model-${model.name}">
                <label for="model-${model.name}" class="model-label">
                    <div class="model-name">${this.escapeHtml(model.name)}</div>
                    <div class="model-desc">${this.escapeHtml(model.desc)}</div>
                </label>
            `;

            modelElement.addEventListener('click', () => {
                document.querySelectorAll('.model-item').forEach(item => item.classList.remove('selected'));
                modelElement.classList.add('selected');
                this.selectedModel = model.name;
                document.getElementById('confirmBtn').disabled = false;
            });

            modelGrid.appendChild(modelElement);
        });
    }

    renderMessages(messages) {
        const messagesContainer = document.getElementById('messagesContainer');
        messagesContainer.innerHTML = '';

        messages.forEach(message => {
            this.addMessage(message.role, message.content, message.timestamp);
        });

        // 为所有代码块添加复制按钮
        messagesContainer.querySelectorAll('.message-content pre').forEach(pre => {
            if (!pre.querySelector('.code-copy-btn')) {
                const copyBtn = document.createElement('button');
                copyBtn.className = 'code-copy-btn';
                copyBtn.innerHTML = '<i class="fas fa-copy"></i>';
                copyBtn.addEventListener('click', () => this.copyCodeBlock(copyBtn));
                pre.appendChild(copyBtn);
            }
        });
    }

    addMessage(role, content, timestamp = Date.now()) {
        const messagesContainer = document.getElementById('messagesContainer');
        const messageElement = document.createElement('div');
        messageElement.className = `message ${role}`;
        
        const formattedContent = this.formatMessageContent(content);
        
        messageElement.innerHTML = `
            <div class="message-content">${formattedContent}</div>
            <div class="message-time">${this.formatTime(timestamp)}</div>
        `;

        messagesContainer.appendChild(messageElement);
        messagesContainer.scrollTop = messagesContainer.scrollHeight;
        
        // 为代码块添加复制按钮
        messageElement.querySelectorAll('.message-content pre').forEach(pre => {
            if (!pre.querySelector('.code-copy-btn')) {
                const copyBtn = document.createElement('button');
                copyBtn.className = 'code-copy-btn';
                copyBtn.innerHTML = '<i class="fas fa-copy"></i>';
                copyBtn.addEventListener('click', () => this.copyCodeBlock(copyBtn));
                pre.appendChild(copyBtn);
            }
        });
        
        return messageElement;
    }

    updateMessageContent(messageElement, content) {
        const contentElement = messageElement.querySelector('.message-content');
        
        // 保存现有的复制按钮
        const existingCopyBtns = contentElement.querySelectorAll('.code-copy-btn');
        
        contentElement.innerHTML = this.formatMessageContent(content);
        
        // 重新高亮代码块
        contentElement.querySelectorAll('pre code').forEach(block => {
            hljs.highlightElement(block);
        });
        
        // 为每个代码块添加复制按钮（如果还没有的话）
        contentElement.querySelectorAll('pre').forEach((pre, index) => {
            if (!pre.querySelector('.code-copy-btn')) {
                const copyBtn = document.createElement('button');
                copyBtn.className = 'code-copy-btn';
                copyBtn.innerHTML = '<i class="fas fa-copy"></i>';
                copyBtn.addEventListener('click', () => this.copyCodeBlock(copyBtn));
                pre.appendChild(copyBtn);
            }
        });
        
        // 滚动到底部
        const messagesContainer = document.getElementById('messagesContainer');
        messagesContainer.scrollTop = messagesContainer.scrollHeight;
    }

    copyCodeBlock(button) {
        console.log('copyCodeBlock called');
        const pre = button.closest('pre');
        console.log('pre element:', pre);
        const code = pre.querySelector('code');
        console.log('code element:', code);
        const textToCopy = code.textContent;
        console.log('text to copy:', textToCopy);
        
        if (!textToCopy) {
            console.error('没有找到要复制的文本');
            this.showToast('复制失败：没有找到代码内容');
            return;
        }
        
        // 尝试使用现代 Clipboard API
        if (navigator.clipboard && navigator.clipboard.writeText) {
            console.log('使用 Clipboard API');
            navigator.clipboard.writeText(textToCopy).then(() => {
                console.log('复制成功');
                this.showToast('复制成功');
            }).catch(err => {
                console.error('Clipboard API 复制失败:', err);
                console.log('尝试使用 fallback 方法');
                this.fallbackCopyText(textToCopy);
            });
        } else {
            console.log('Clipboard API 不可用，使用 fallback 方法');
            this.fallbackCopyText(textToCopy);
        }
    }

    fallbackCopyText(text) {
        console.log('使用 fallback 复制方法');
        
        const textArea = document.createElement('textarea');
        textArea.value = text;
        textArea.style.position = 'fixed';
        textArea.style.left = '-999999px';
        textArea.style.top = '-999999px';
        document.body.appendChild(textArea);
        
        textArea.focus();
        textArea.select();
        
        try {
            const successful = document.execCommand('copy');
            if (successful) {
                console.log('Fallback 复制成功');
                this.showToast('复制成功');
            } else {
                console.error('Fallback 复制失败');
                this.showToast('复制失败');
            }
        } catch (err) {
            console.error('Fallback 复制异常:', err);
            this.showToast('复制失败');
        }
        
        document.body.removeChild(textArea);
    }

    // 工具方法
    toggleSidebar() {
        const sidebar = document.querySelector('.sidebar');
        const menuBtn = document.getElementById('menuBtn');
        const overlay = document.getElementById('sidebarOverlay');
        
        if (sidebar) {
            sidebar.classList.toggle('open');
            
            if (menuBtn) {
                if (sidebar.classList.contains('open')) {
                    menuBtn.innerHTML = '<i class="fas fa-times"></i>';
                    // 只在移动端（屏幕宽度 <= 768px）时阻止主页面滚动
                    if (window.innerWidth <= 768) {
                        document.body.classList.add('sidebar-open');
                    }
                } else {
                    menuBtn.innerHTML = '<i class="fas fa-bars"></i>';
                    document.body.classList.remove('sidebar-open');
                }
            }
            
            if (overlay) {
                overlay.classList.toggle('show');
            }
        }
    }

    closeSidebar() {
        const sidebar = document.querySelector('.sidebar');
        const menuBtn = document.getElementById('menuBtn');
        const overlay = document.getElementById('sidebarOverlay');
        
        if (sidebar) {
            sidebar.classList.remove('open');
        }
        
        if (menuBtn) {
            menuBtn.innerHTML = '<i class="fas fa-bars"></i>';
        }
        
        if (overlay) {
            overlay.classList.remove('show');
        }
        
        document.body.classList.remove('sidebar-open');
    }

    decodeJsonString(jsonString) {
        try {
            // 解析 JSON 字符串，处理 Unicode 转义
            return JSON.parse(jsonString);
        } catch (error) {
            console.error('JSON 解码失败:', error);
            return jsonString;
        }
    }

    formatMessageContent(content) {
        if (typeof marked === 'undefined') {
            console.error('marked 库未加载，请检查网络连接或 CDN 链接');
            return this.escapeHtml(content);
        }

        marked.setOptions({
            breaks: true,
            gfm: true,
            headerIds: false,
            mangle: false
        });

        if (typeof hljs === 'undefined') {
            console.error('highlight.js 库未加载，请检查网络连接或 CDN 链接');
            return marked.parse(content);
        }

        const renderer = new marked.Renderer();
        const originalCodeRenderer = renderer.code.bind(renderer);
        
        renderer.code = function(code, language) {
            const validLanguage = hljs.getLanguage(language) ? language : 'plaintext';
            const highlighted = hljs.highlight(code, { language: validLanguage }).value;
            return `<pre><code class="hljs language-${validLanguage}">${highlighted}</code></pre>`;
        };

        return marked.parse(content, { renderer });
    }

    formatTime(timestamp) {
        // 如果时间戳是秒级（小于 10000000000），转换为毫秒级
        const timestampMs = timestamp < 10000000000 ? timestamp * 1000 : timestamp;
        const date = new Date(timestampMs);
        return date.toLocaleString('zh-CN', {
            year: 'numeric',
            month: '2-digit',
            day: '2-digit',
            hour: '2-digit',
            minute: '2-digit'
        });
    }

    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }

    updateCharCount(count) {
        const charCountElement = document.getElementById('charCount');
        const messageInput = document.getElementById('messageInput');
        const maxLength = 2000;
        
        charCountElement.textContent = `${count} / ${maxLength}`;
        
        // 超过限制时显示红色
        if (count > maxLength) {
            charCountElement.style.color = '#ff4757';
        } else {
            charCountElement.style.color = '#666';
        }
    }

    autoResizeTextarea(textarea) {
        const maxLength = 2000;
        const currentLength = textarea.value.length;
        
        // 限制输入长度
        if (currentLength > maxLength) {
            textarea.value = textarea.value.substring(0, maxLength);
            this.updateCharCount(maxLength);
            return;
        }
        
        // 重置高度以获取正确的scrollHeight
        textarea.style.height = 'auto';
        
        // 计算新高度
        const newHeight = Math.min(textarea.scrollHeight, 200);
        const minHeight = 40;
        
        // 设置高度
        textarea.style.height = Math.max(newHeight, minHeight) + 'px';
    }

    setInputDisabled(disabled) {
        document.getElementById('messageInput').disabled = disabled;
        document.getElementById('sendBtn').disabled = disabled;
    }

    showError(message) {
        alert(message);
    }

    clearChatMessages() {
        document.getElementById('messagesContainer').innerHTML = '';
    }

    showModelModal() {
        this.renderModelGrid();
        document.getElementById('modelModal').style.display = 'flex';
        this.selectedModel = null;
        document.getElementById('confirmBtn').disabled = true;
    }

    hideModelModal() {
        document.getElementById('modelModal').style.display = 'none';
    }

    showWelcomeScreen() {
        document.getElementById('welcomeScreen').style.display = 'flex';
        document.getElementById('chatInterface').style.display = 'none';
    }

    showChatInterface() {
        document.getElementById('welcomeScreen').style.display = 'none';
        document.getElementById('chatInterface').style.display = 'flex';
        this.clearChatMessages();
    }

    showToast(message, duration = 2000) {
        console.log('showToast called with message:', message);
        let toast = document.querySelector('.toast');
        
        if (!toast) {
            console.log('Creating new toast element');
            toast = document.createElement('div');
            toast.className = 'toast';
            document.body.appendChild(toast);
        }
        
        toast.textContent = message;
        toast.classList.add('show');
        console.log('Toast element:', toast);
        console.log('Toast classes:', toast.className);
        
        setTimeout(() => {
            toast.classList.remove('show');
            console.log('Toast hidden');
        }, duration);
    }
}

// 初始化应用
const chatApp = new ChatApp();